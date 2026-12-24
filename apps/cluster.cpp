#include "iso.hpp"
#include <thread>
#include <mutex>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <random>
#include <sys/stat.h>

const int B=50;
const int SCALE=10000;
int K,T;
string dir;
chrono::steady_clock::time_point t0;

double secs(){
    return chrono::duration<double>(chrono::steady_clock::now()-t0).count();
}

uint64_t parse(string s){
    uint64_t m=0;
    for(int i=0;i+1<(int)s.size();i+=2) m|=1ULL<<(SUITS.find(s[i+1])*13+RANKS.find(s[i]));
    return m;
}

int dist(const int16_t *a,const int16_t *b){
    int d=0;
    for(int j=0;j<B;j++) d+=abs(a[j]-b[j]);
    return d;
}

double mean_eq(const int16_t *c){
    double m=0;
    for(int j=0;j<B;j++) m+=(1.0-c[j]/(double)SCALE)/B;
    return m;
}

struct KMeans{
    long long n;
    const int16_t *X;
    vector<double> w;
    vector<int16_t> C;
    vector<uint16_t> lab;

    void init(mt19937_64 &rng){
        long long m=min(n,200000LL);
        vector<long long> pick(m);
        for(long long i=0;i<m;i++) pick[i]=rng()%n;
        C.assign((long long)K*B,0);
        vector<double> d2(m,1e30);
        long long first=pick[rng()%m];
        for(int j=0;j<B;j++) C[j]=X[first*B+j];
        for(int k=1;k<K;k++){
            double tot=0;
            for(long long i=0;i<m;i++){
                double d=dist(X+pick[i]*B,&C[(k-1)*B]);
                d2[i]=min(d2[i],d*d);
                tot+=d2[i]*w[pick[i]];
            }
            double r=uniform_real_distribution<double>(0,tot)(rng);
            long long chosen=pick[m-1];
            for(long long i=0;i<m;i++){
                r-=d2[i]*w[pick[i]];
                if(r<=0){
                    chosen=pick[i];
                    break;
                }
            }
            for(int j=0;j<B;j++) C[(long long)k*B+j]=X[chosen*B+j];
        }
    }

    double assign_step(vector<double> &sums,vector<double> &wsum,long long &changed,long long &far_i){
        vector<thread> pool;
        vector<vector<double>> ts(T,vector<double>((long long)K*B,0)),tw(T,vector<double>(K,0));
        vector<double> tcost(T,0);
        vector<long long> tch(T,0),tfar(T,0);
        vector<int> tfd(T,-1);
        for(int t=0;t<T;t++){
            pool.push_back(thread([&,t](){
                long long a=n*t/T,b=n*(t+1)/T;
                for(long long i=a;i<b;i++){
                    const int16_t *x=X+i*B;
                    int best=1<<30,bk=0;
                    for(int k=0;k<K;k++){
                        int d=dist(x,&C[(long long)k*B]);
                        if(d<best){
                            best=d;
                            bk=k;
                        }
                    }
                    if(lab[i]!=bk){
                        tch[t]++;
                        lab[i]=bk;
                    }
                    tcost[t]+=best*w[i];
                    if(best>tfd[t]){
                        tfd[t]=best;
                        tfar[t]=i;
                    }
                    double *s=&ts[t][(long long)bk*B];
                    for(int j=0;j<B;j++) s[j]+=w[i]*x[j];
                    tw[t][bk]+=w[i];
                }
            }));
        }
        for(auto &th:pool) th.join();
        sums.assign((long long)K*B,0);
        wsum.assign(K,0);
        double cost=0;
        changed=0;
        int fd=-1;
        for(int t=0;t<T;t++){
            for(long long q=0;q<(long long)K*B;q++) sums[q]+=ts[t][q];
            for(int k=0;k<K;k++) wsum[k]+=tw[t][k];
            cost+=tcost[t];
            changed+=tch[t];
            if(tfd[t]>fd){
                fd=tfd[t];
                far_i=tfar[t];
            }
        }
        return cost;
    }

    void run(int maxit,double W){
        lab.assign(n,65535);
        for(int it=1;it<=maxit;it++){
            vector<double> sums,wsum;
            long long changed,far_i=0;
            double cost=assign_step(sums,wsum,changed,far_i);
            int empty=0;
            for(int k=0;k<K;k++){
                if(wsum[k]<=0){
                    empty++;
                    for(int j=0;j<B;j++) C[(long long)k*B+j]=X[far_i*B+j];
                    continue;
                }
                for(int j=0;j<B;j++) C[(long long)k*B+j]=(int16_t)llround(sums[(long long)k*B+j]/wsum[k]);
            }
            double frac=(double)changed/n;
            cout<<fixed<<setprecision(5)<<"    iter "<<setw(2)<<it<<"   avg EMD to center "<<cost/W/SCALE/B<<"   moved "<<setprecision(2)<<setw(6)<<100*frac<<"%   empty "<<empty<<"   "<<setprecision(1)<<secs()<<"s"<<endl;
            if(it>1&&frac<0.001&&empty==0) break;
        }
    }

    void relabel(){
        vector<pair<double,int>> o(K);
        for(int k=0;k<K;k++) o[k]={mean_eq(&C[(long long)k*B]),k};
        sort(o.begin(),o.end());
        vector<int> newid(K);
        vector<int16_t> C2((long long)K*B);
        for(int r=0;r<K;r++){
            newid[o[r].second]=r;
            for(int j=0;j<B;j++) C2[(long long)r*B+j]=C[(long long)o[r].second*B+j];
        }
        C=C2;
        for(long long i=0;i<n;i++) lab[i]=newid[lab[i]];
    }

    int nearest(const int16_t *x){
        int best=1<<30,bk=0;
        for(int k=0;k<K;k++){
            int d=dist(x,&C[(long long)k*B]);
            if(d<best){
                best=d;
                bk=k;
            }
        }
        return bk;
    }
};

void save(string name,const void *p,long long bytes){
    ofstream o(dir+"/"+name,ios::binary);
    o.write((const char*)p,bytes);
}

vector<double> flat_weights(Iso &iso){
    vector<double> w(iso.total);
    for(int c=0;c<(int)iso.holes.size();c++){
        for(long long p=0;p<(long long)iso.weight[c].size();p++) w[iso.offset[c]+p]=iso.weight[c][p];
    }
    return w;
}

void report(Iso &iso,KMeans &km,vector<string> ex,int totalruns){
    vector<double> bw(K,0);
    double W=0;
    for(long long i=0;i<km.n;i++){
        bw[km.lab[i]]+=km.w[i];
        W+=km.w[i];
    }
    double mn=1,mx=0;
    for(int k=0;k<K;k++){
        mn=min(mn,bw[k]/W);
        mx=max(mx,bw[k]/W);
    }
    cout<<fixed<<setprecision(3)<<"  bucket sizes: smallest "<<100*mn<<"% of hands, biggest "<<100*mx<<"%\n";
    for(int i=0;i+2<(int)ex.size();i+=3){
        long long idx=iso.index(parse(ex[i+1]),parse(ex[i+2]));
        int b=km.lab[idx];
        cout<<"  "<<setw(22)<<left<<ex[i]<<right<<" "<<ex[i+1]<<" on "<<setw(8)<<left<<ex[i+2]<<right<<"  bucket "<<setw(3)<<b<<" of "<<K<<"   (bucket avg equity "<<setprecision(1)<<100*mean_eq(&km.C[(long long)b*B])<<"%)\n";
    }
    (void)totalruns;
}

int main(int argc,char **argv){
    if(argc<2){
        cout<<"usage: cluster K [threads] [flop|turn|river|all]\n";
        return 1;
    }
    K=stoi(argv[1]);
    T=4;
    if(argc>2) T=stoi(argv[2]);
    string what="all";
    if(argc>3) what=argv[3];
    dir="data/buckets_"+to_string(K);
    mkdir("data",0755);
    mkdir(dir.c_str(),0755);
    t0=chrono::steady_clock::now();
    mt19937_64 rng(42);
    cout<<K<<" buckets per street, "<<T<<" threads, saving to "<<dir<<"\n";

    if(what=="all"||what=="flop"){
        cout<<"\nflop\n";
        ifstream f("data/flop_hist.bin",ios::binary);
        if(!f.is_open()){
            cout<<"ERROR: data/flop_hist.bin missing, run histograms flop first\n";
            return 1;
        }
        Iso iso;
        iso.build(3,true);
        long long n=iso.total;
        vector<uint16_t> h(n*B);
        f.read((char*)h.data(),h.size()*2);
        vector<int16_t> X(n*B);
        for(long long i=0;i<n;i++){
            int cum=0;
            for(int j=0;j<B;j++){
                cum+=h[i*B+j];
                X[i*B+j]=(int16_t)((cum*SCALE+540)/1081);
            }
        }
        vector<uint16_t>().swap(h);
        KMeans km;
        km.n=n;
        km.X=X.data();
        km.w=flat_weights(iso);
        double W=0;
        for(double x:km.w) W+=x;
        cout<<"  "<<n<<" spots loaded, "<<secs()<<"s\n";
        km.init(rng);
        cout<<"  k-means++ start done, "<<secs()<<"s\n";
        km.run(40,W);
        km.relabel();
        save("flop.bin",km.lab.data(),km.lab.size()*2);
        save("flop_centers.bin",km.C.data(),km.C.size()*2);
        report(iso,km,{"flush+straight draw","9h8h","7h6c2h","medium pair","8c8d","Kh7s3c","set","7c7d","7h2s9c","nothing","3c2d","AhKsQh","top pair top kicker","AsKd","Kh7s3c"},0);
    }

    if(what=="all"||what=="turn"){
        cout<<"\nturn\n";
        ifstream f("data/turn_hist.bin",ios::binary);
        if(!f.is_open()){
            cout<<"ERROR: data/turn_hist.bin missing, run histograms turn first\n";
            return 1;
        }
        Iso iso;
        iso.build(4,true);
        long long n=iso.total;
        vector<uint8_t> h(n*B);
        f.read((char*)h.data(),h.size());
        vector<double> w=flat_weights(iso);
        vector<double> cw(n);
        double W=0;
        for(long long i=0;i<n;i++){
            W+=w[i];
            cw[i]=W;
        }
        long long m=min(n,2000000LL);
        vector<int16_t> X(m*B);
        vector<long long> src(m);
        for(long long s=0;s<m;s++){
            double r=uniform_real_distribution<double>(0,W)(rng);
            long long i=lower_bound(cw.begin(),cw.end(),r)-cw.begin();
            if(i>=n) i=n-1;
            src[s]=i;
            int cum=0;
            for(int j=0;j<B;j++){
                cum+=h[i*B+j];
                X[s*B+j]=(int16_t)((cum*SCALE+23)/46);
            }
        }
        vector<double>().swap(cw);
        KMeans km;
        km.n=m;
        km.X=X.data();
        km.w.assign(m,1.0);
        cout<<"  "<<n<<" spots, clustering a weighted sample of "<<m<<", "<<secs()<<"s\n";
        km.init(rng);
        cout<<"  k-means++ start done, "<<secs()<<"s\n";
        km.run(40,(double)m);
        km.relabel();
        cout<<"  assigning all "<<n<<" spots to their nearest center...\n";
        vector<uint16_t> lab(n);
        vector<thread> pool;
        for(int t=0;t<T;t++){
            pool.push_back(thread([&,t](){
                int16_t x[B];
                long long a=n*t/T,b=n*(t+1)/T;
                for(long long i=a;i<b;i++){
                    int cum=0;
                    for(int j=0;j<B;j++){
                        cum+=h[i*B+j];
                        x[j]=(int16_t)((cum*SCALE+23)/46);
                    }
                    lab[i]=km.nearest(x);
                }
            }));
        }
        for(auto &th:pool) th.join();
        cout<<"  done, "<<secs()<<"s\n";
        save("turn.bin",lab.data(),lab.size()*2);
        save("turn_centers.bin",km.C.data(),km.C.size()*2);
        KMeans full;
        full.n=n;
        full.lab=lab;
        full.w=w;
        full.C=km.C;
        report(iso,full,{"flush+straight draw","9h8h","7h6c2hKs","medium pair","8c8d","Kh7s3c2d","quads","AsAh","AdAc7h2s","nothing","3c2d","AhKsQh9c","top pair top kicker","AsKd","Kh7s3c2d"},0);
    }

    if(what=="all"||what=="river"){
        cout<<"\nriver\n";
        ifstream f("data/river_equity.bin",ios::binary);
        if(!f.is_open()){
            cout<<"ERROR: data/river_equity.bin missing, run river_equity first\n";
            return 1;
        }
        Iso iso;
        iso.build(5,true);
        for(auto &v:iso.boards) vector<uint64_t>().swap(v);
        long long n=iso.total;
        vector<uint16_t> e(n);
        f.read((char*)e.data(),e.size()*2);
        vector<double> vw(65536,0);
        double W=0;
        for(int c=0;c<(int)iso.holes.size();c++){
            for(long long p=0;p<(long long)iso.weight[c].size();p++){
                vw[e[iso.offset[c]+p]]+=iso.weight[c][p];
                W+=iso.weight[c][p];
            }
        }
        int distinct=0;
        for(int v=0;v<65536;v++) if(vw[v]>0) distinct++;
        vector<uint16_t> vb(65536,0);
        double left=W,cur=0;
        int b=0,values_left=distinct;
        for(int v=0;v<65536;v++){
            if(vw[v]<=0){
                vb[v]=b;
                continue;
            }
            if(cur>0&&b<K-1&&(cur+vw[v]/2>left/(K-b)||values_left<=K-1-b)){
                left-=cur;
                cur=0;
                b++;
            }
            vb[v]=b;
            cur+=vw[v];
            values_left--;
        }
        vector<uint16_t> lab(n);
        for(long long i=0;i<n;i++) lab[i]=vb[e[i]];
        save("river.bin",lab.data(),lab.size()*2);
        vector<double> bw(K,0),lo(K,2),hi(K,-1);
        for(int v=0;v<65536;v++){
            if(vw[v]<=0) continue;
            bw[vb[v]]+=vw[v];
            lo[vb[v]]=min(lo[vb[v]],v/65534.0);
            hi[vb[v]]=max(hi[vb[v]],v/65534.0);
        }
        int empty=0;
        double mn=1,mx=0;
        for(int k=0;k<K;k++){
            if(bw[k]<=0) empty++;
            else{
                mn=min(mn,bw[k]/W);
                mx=max(mx,bw[k]/W);
            }
        }
        cout<<fixed<<setprecision(3)<<"  "<<n<<" spots cut into "<<K<<" equal-size equity slices, empty "<<empty<<", smallest "<<100*mn<<"%, biggest "<<100*mx<<"% (ideal "<<100.0/K<<"%)\n";
        cout<<setprecision(1)<<"  bucket 0: equity "<<100*lo[0]<<"-"<<100*hi[0]<<"%,  bucket "<<K/2<<": "<<100*lo[K/2]<<"-"<<100*hi[K/2]<<"%,  bucket "<<K-1<<": "<<100*lo[K-1]<<"-"<<100*hi[K-1]<<"%\n";
        cout<<"  done, "<<secs()<<"s\n";
    }
    cout<<"\ntotal "<<secs()/60<<" min\n";
    return 0;
}
