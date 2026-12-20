#include "iso.hpp"
#include "equity.hpp"
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <random>

Iso iso;
vector<uint64_t> cboards;
vector<uint16_t> table;
atomic<int> next_board(0);
atomic<long long> writes(0);
mutex mu;
double wsum=0;
int done_boards=0;
chrono::steady_clock::time_point t0;

double secs(){
    return chrono::duration<double>(chrono::steady_clock::now()-t0).count();
}

void work(int limit){
    double my_wsum=0;
    long long my_writes=0;
    while(true){
        int bi=next_board++;
        if(bi>=limit) break;
        uint64_t B=cboards[bi];
        vector<int> stab;
        for(int i=0;i<24;i++){
            if(apply_perm(B,PERMS[i])==B) stab.push_back(i);
        }
        vector<int> rest;
        for(int c=0;c<52;c++){
            if(!((B>>c)&1)) rest.push_back(c);
        }
        int m=rest.size();
        vector<int> ha,hb,sc;
        vector<vector<int>> by(52);
        for(int i=0;i<m;i++){
            for(int j=i+1;j<m;j++){
                int s=eval7(B|(1ULL<<rest[i])|(1ULL<<rest[j]));
                ha.push_back(rest[i]);
                hb.push_back(rest[j]);
                sc.push_back(s);
                by[rest[i]].push_back(s);
                by[rest[j]].push_back(s);
            }
        }
        vector<int> all=sc;
        sort(all.begin(),all.end());
        for(int c:rest) sort(by[c].begin(),by[c].end());
        for(int h=0;h<(int)sc.size();h++){
            uint64_t H=(1ULL<<ha[h])|(1ULL<<hb[h]);
            bool mine=true;
            for(int i:stab){
                if(apply_perm(H,PERMS[i])<H){
                    mine=false;
                    break;
                }
            }
            if(!mine) continue;
            int s=sc[h];
            vector<int> &x=by[ha[h]];
            vector<int> &y=by[hb[h]];
            long long less=(lower_bound(all.begin(),all.end(),s)-all.begin())-(lower_bound(x.begin(),x.end(),s)-x.begin())-(lower_bound(y.begin(),y.end(),s)-y.begin());
            long long eq_all=upper_bound(all.begin(),all.end(),s)-lower_bound(all.begin(),all.end(),s);
            long long eq_x=upper_bound(x.begin(),x.end(),s)-lower_bound(x.begin(),x.end(),s);
            long long eq_y=upper_bound(y.begin(),y.end(),s)-lower_bound(y.begin(),y.end(),s);
            long long ties=eq_all-eq_x-eq_y+1;
            double e=(less+ties*0.5)/990.0;
            pair<int,long long> l=iso.locate(H,B);
            table[iso.offset[l.first]+l.second]=(uint16_t)llround(e*65534);
            my_wsum+=e*iso.weight[l.first][l.second];
            my_writes++;
        }
        if(bi%5000==0){
            lock_guard<mutex> g(mu);
            cout<<fixed<<setprecision(1)<<"  board "<<setw(6)<<bi<<"/"<<limit<<"   "<<setw(6)<<secs()<<"s"<<endl;
        }
    }
    lock_guard<mutex> g(mu);
    wsum+=my_wsum;
    writes+=my_writes;
}

double table_eq(uint64_t H,uint64_t B){
    return table[iso.index(H,B)]/65534.0;
}

int main(int argc,char **argv){
    int threads=4;
    if(argc>1) threads=stoi(argv[1]);
    t0=chrono::steady_clock::now();

    for(int a=0;a<52;a++) for(int b=a+1;b<52;b++) for(int c=b+1;c<52;c++) for(int d=c+1;d<52;d++) for(int e=d+1;e<52;e++){
        uint64_t B=(1ULL<<a)|(1ULL<<b)|(1ULL<<c)|(1ULL<<d)|(1ULL<<e);
        bool ok=true;
        for(auto &p:PERMS){
            if(apply_perm(B,p)<B){
                ok=false;
                break;
            }
        }
        if(ok) cboards.push_back(B);
    }
    int limit=cboards.size();
    if(argc>2) limit=min(limit,stoi(argv[2]));
    cout<<"canonical 5-card boards: "<<cboards.size()<<"   (using "<<limit<<")\n";

    cout<<"building river index...\n";
    iso.build(5,true);
    cout<<"  "<<iso.total<<" river spots, "<<secs()<<"s\n";
    table.assign(iso.total,65535);

    cout<<"computing equities with "<<threads<<" threads\n";
    vector<thread> pool;
    for(int i=0;i<threads;i++) pool.push_back(thread(work,limit));
    for(auto &t:pool) t.join();
    cout<<"  done, "<<writes<<" spots written, "<<secs()<<"s\n";

    long long empty=0;
    for(auto v:table) if(v==65535) empty++;
    cout<<"  empty spots: "<<empty<<"\n";

    if(limit==(int)cboards.size()){
        cout<<fixed<<setprecision(7)<<"  average equity over all "<<iso.raw<<" raw river spots: "<<wsum/iso.raw<<"   (must be 0.5)\n";
        ofstream f("data/river_equity.bin",ios::binary);
        if(!f.is_open()){
            cout<<"  ERROR: can't write data/river_equity.bin, run this from the noregrets folder\n";
            return 1;
        }
        f.write((char*)table.data(),table.size()*sizeof(uint16_t));
        cout<<"  saved data/river_equity.bin ("<<table.size()*2/1000000<<" MB)\n";
    }

    cout<<"\nspot checks vs brute force (every opponent hand, eval7 each time)\n";
    mt19937_64 r(1);
    double worst=0;
    int checked=0;
    for(int it=0;it<3000&&checked<500;it++){
        vector<int> d(52);
        for(int i=0;i<52;i++) d[i]=i;
        shuffle(d.begin(),d.end(),r);
        uint64_t H=(1ULL<<d[0])|(1ULL<<d[1]);
        uint64_t B=0;
        for(int i=2;i<7;i++) B|=1ULL<<d[i];
        long long idx=iso.index(H,B);
        if(table[idx]==65535) continue;
        double w=0,t=0,n=0;
        int hs=eval7(H|B);
        for(int a=0;a<52;a++){
            for(int b=a+1;b<52;b++){
                uint64_t O=(1ULL<<a)|(1ULL<<b);
                if(O&(H|B)) continue;
                int os=eval7(O|B);
                if(hs>os) w++;
                else if(hs==os) t++;
                n++;
            }
        }
        double ex=(w+t/2)/n;
        worst=max(worst,fabs(ex-table_eq(H,B)));
        checked++;
    }
    cout<<scientific<<setprecision(2)<<"  "<<checked<<" random spots, biggest difference "<<worst<<"   (rounding to 16 bits allows up to ~8e-06)\n";
    return 0;
}
