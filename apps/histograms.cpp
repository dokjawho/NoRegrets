#include "iso.hpp"
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <random>

const int BINS=50;
Iso riv,iso;
vector<uint16_t> req;
vector<unsigned char> hist;
vector<uint16_t> hist2;
vector<long long> work_c,work_a,work_b;
atomic<int> next_work(0);
mutex mu;
int k_board;
long long done_spots=0;
chrono::steady_clock::time_point t0;

double secs(){
    return chrono::duration<double>(chrono::steady_clock::now()-t0).count();
}

double river_eq(uint64_t h,uint64_t b){
    return req[riv.index(h,b)]/65534.0;
}

int bin_of(double e){
    int x=(int)(e*BINS);
    if(x>=BINS) x=BINS-1;
    return x;
}

void spot_hist(uint64_t h,uint64_t b,vector<int> &cnt){
    for(int i=0;i<BINS;i++) cnt[i]=0;
    uint64_t used=h|b;
    if(k_board==4){
        for(int r=0;r<52;r++){
            if((used>>r)&1) continue;
            cnt[bin_of(river_eq(h,b|(1ULL<<r)))]++;
        }
    }
    else{
        for(int t=0;t<52;t++){
            if((used>>t)&1) continue;
            for(int r=t+1;r<52;r++){
                if((used>>r)&1) continue;
                cnt[bin_of(river_eq(h,b|(1ULL<<t)|(1ULL<<r)))]++;
            }
        }
    }
}

void work(int limit){
    vector<int> cnt(BINS);
    while(true){
        int w=next_work++;
        if(w>=limit) break;
        int c=work_c[w];
        for(long long p=work_a[w];p<work_b[w];p++){
            spot_hist(iso.holes[c],iso.boards[c][p],cnt);
            long long idx=iso.offset[c]+p;
            for(int i=0;i<BINS;i++){
                if(k_board==4) hist[idx*BINS+i]=cnt[i];
                else hist2[idx*BINS+i]=cnt[i];
            }
        }
        lock_guard<mutex> g(mu);
        done_spots+=work_b[w]-work_a[w];
        if(w%100==0){
            double s=secs();
            cout<<fixed<<setprecision(1)<<"  "<<setw(9)<<done_spots<<" spots   "<<setw(6)<<s<<"s"<<endl;
        }
    }
}

uint64_t parse(string s){
    uint64_t m=0;
    for(int i=0;i+1<(int)s.size();i+=2) m|=1ULL<<(SUITS.find(s[i+1])*13+RANKS.find(s[i]));
    return m;
}

void draw(string name,string hs,string bs){
    uint64_t h=parse(hs),b=parse(bs);
    vector<int> cnt(BINS);
    spot_hist(h,b,cnt);
    int total=0;
    for(int x:cnt) total+=x;
    cout<<"\n  "<<name<<"   "<<hs<<" on "<<bs<<"\n";
    for(int g=0;g<10;g++){
        int s=0;
        for(int i=g*5;i<g*5+5;i++) s+=cnt[i];
        cout<<"    "<<setw(3)<<g*10<<"-"<<setw(3)<<g*10+10<<"%  "<<string((s*60+total-1)/total,'#')<<" "<<s<<"\n";
    }
}

int main(int argc,char **argv){
    if(argc<2){
        cout<<"usage: histograms turn|flop [threads] [test]\n";
        return 1;
    }
    string mode=argv[1];
    k_board=4;
    if(mode=="flop") k_board=3;
    int threads=4;
    if(argc>2) threads=stoi(argv[2]);
    bool test=argc>3;
    t0=chrono::steady_clock::now();

    ifstream f("data/river_equity.bin",ios::binary);
    if(!f.is_open()){
        cout<<"ERROR: data/river_equity.bin not found, run river_equity first (from the noregrets folder)\n";
        return 1;
    }
    cout<<"building river index...\n";
    riv.build(5,true);
    vector<vector<unsigned char>>().swap(riv.weight);
    req.resize(riv.total);
    f.read((char*)req.data(),req.size()*sizeof(uint16_t));
    cout<<"  loaded river table, "<<secs()<<"s\n";

    iso.build(k_board,true);
    cout<<mode<<" spots: "<<iso.total<<"\n";
    for(int c=0;c<(int)iso.holes.size();c++){
        for(long long a=0;a<(long long)iso.boards[c].size();a+=20000){
            work_c.push_back(c);
            work_a.push_back(a);
            work_b.push_back(min(a+20000,(long long)iso.boards[c].size()));
        }
    }
    int limit=work_c.size();
    if(test){
        mt19937 r(5);
        for(int i=limit-1;i>0;i--){
            int j=r()%(i+1);
            swap(work_c[i],work_c[j]);
            swap(work_a[i],work_a[j]);
            swap(work_b[i],work_b[j]);
        }
        limit=max(1,limit/50);
    }
    if(k_board==4) hist.assign(iso.total*BINS,0);
    else hist2.assign(iso.total*BINS,0);

    double ts=secs();
    cout<<"computing histograms with "<<threads<<" threads"<<(test?" (test: 2% of spots)":"")<<"\n";
    vector<thread> pool;
    for(int i=0;i<threads;i++) pool.push_back(thread(work,limit));
    for(auto &t:pool) t.join();
    double took=secs()-ts;
    cout<<fixed<<setprecision(1)<<"  "<<done_spots<<" spots in "<<took<<"s";
    if(test) cout<<"   -> full run would take about "<<took*iso.total/done_spots/60<<" min";
    cout<<"\n";

    int need=46;
    if(k_board==3) need=1081;
    long long bad=0,filled=0;
    for(long long i=0;i<iso.total;i++){
        int s=0;
        for(int j=0;j<BINS;j++){
            if(k_board==4) s+=hist[i*BINS+j];
            else s+=hist2[i*BINS+j];
        }
        if(s==0) continue;
        filled++;
        if(s!=need) bad++;
    }
    cout<<"  histograms filled: "<<filled<<", ones not adding up to "<<need<<": "<<bad<<"\n";

    cout<<"\nspot checks: histogram's average (exact) vs brute force equity vs a random hand\n";
    mt19937_64 r(9);
    double worst=0;
    for(int it=0;it<20;it++){
        vector<int> d(52);
        for(int i=0;i<52;i++) d[i]=i;
        shuffle(d.begin(),d.end(),r);
        uint64_t h=(1ULL<<d[0])|(1ULL<<d[1]);
        uint64_t b=0;
        for(int i=2;i<2+k_board;i++) b|=1ULL<<d[i];
        uint64_t used=h|b;
        double look=0,lookn=0,w=0,n=0;
        vector<int> rest;
        for(int c=0;c<52;c++) if(!((used>>c)&1)) rest.push_back(c);
        vector<uint64_t> runs;
        if(k_board==4){
            for(int x:rest) runs.push_back(1ULL<<x);
        }
        else{
            for(int i=0;i<(int)rest.size();i++) for(int j=i+1;j<(int)rest.size();j++) runs.push_back((1ULL<<rest[i])|(1ULL<<rest[j]));
        }
        int step=1;
        if(k_board==3) step=10;
        for(int ri=0;ri<(int)runs.size();ri+=step){
            uint64_t full=b|runs[ri];
            look+=river_eq(h,full);
            lookn++;
            int hs=eval7(h|full);
            for(int a=0;a<52;a++){
                if(((h|full)>>a)&1) continue;
                for(int c=a+1;c<52;c++){
                    if(((h|full)>>c)&1) continue;
                    int os=eval7(full|(1ULL<<a)|(1ULL<<c));
                    if(hs>os) w++;
                    else if(hs==os) w+=0.5;
                    n++;
                }
            }
        }
        worst=max(worst,fabs(look/lookn-w/n));
    }
    cout<<scientific<<setprecision(2)<<"  20 random spots, biggest difference "<<worst<<"   (16-bit rounding allows ~8e-06)\n"<<fixed;

    if(k_board==4){
        draw("flush draw + open-ended straight draw","9h8h","7h6c2hKs");
        draw("medium pair","8c8d","Kh7s3c2d");
        draw("quads (the nuts)","AsAh","AdAc7h2s");
        draw("nothing","3c2d","AhKsQh9c");
    }
    else{
        draw("flush draw + open-ended straight draw","9h8h","7h6c2h");
        draw("medium pair","8c8d","Kh7s3c");
        draw("set","7c7d","7h2s9c");
        draw("nothing","3c2d","AhKsQh");
    }

    if(!test){
        string out="data/"+mode+"_hist.bin";
        ofstream o(out,ios::binary);
        long long bytes=hist.size();
        if(k_board==4) o.write((char*)hist.data(),hist.size());
        else{
            o.write((char*)hist2.data(),hist2.size()*2);
            bytes=hist2.size()*2;
        }
        cout<<"\nsaved "<<out<<" ("<<bytes/1000000<<" MB)\n";
    }
    cout<<"total time "<<secs()/60<<" min\n";
    return 0;
}
