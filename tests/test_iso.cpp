#include "../apps/iso.hpp"
#include <chrono>
#include <random>

int passed=0,failed=0;

void check(string name,bool ok){
    if(ok) passed++;
    else failed++;
    string res="FAIL";
    if(ok) res="ok  ";
    cout<<"  "<<res<<"  "<<name<<"\n";
}

double now(){
    return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc,char **argv){
    bool river=argc>1&&string(argv[1])=="river";
    vector<string> names={"preflop","","","flop","turn","river"};
    vector<long long> expect={169,0,0,1286792,13960050,123156254};
    vector<long long> raw_expect={1326,0,0,25989600,305377800,2809475760LL};
    vector<int> ks={0,3,4};
    if(river) ks={5};

    for(int k:ks){
        Iso iso;
        double t=now();
        iso.build(k,k<=4);
        double sec=now()-t;
        cout<<names[k]<<": "<<iso.total<<" canonical, "<<iso.raw<<" raw, "<<sec<<"s\n";
        check(names[k]+" canonical count "+to_string(iso.total)+" (expected "+to_string(expect[k])+")",iso.total==expect[k]);
        check(names[k]+" orbit sizes add back up to every raw combo "+to_string(iso.raw),iso.raw==raw_expect[k]);
        if(k==0||k==5) continue;

        mt19937_64 r(k);
        bool same=true,strength=true,range=true;
        for(int it=0;it<200000;it++){
            vector<int> d(52);
            for(int i=0;i<52;i++) d[i]=i;
            shuffle(d.begin(),d.end(),r);
            uint64_t hole=(1ULL<<d[0])|(1ULL<<d[1]);
            uint64_t board=0;
            for(int i=0;i<k;i++) board|=1ULL<<d[2+i];
            vector<int> &p=PERMS[r()%24];
            uint64_t h2=apply_perm(hole,p),b2=apply_perm(board,p);
            long long a=iso.index(hole,board);
            long long b=iso.index(h2,b2);
            if(a!=b) same=false;
            if(a<0||a>=iso.total) range=false;
            pair<uint64_t,uint64_t> cf=canon(hole,board);
            if(iso.boards[lower_bound(iso.holes.begin(),iso.holes.end(),cf.first)-iso.holes.begin()][a-iso.offset[lower_bound(iso.holes.begin(),iso.holes.end(),cf.first)-iso.holes.begin()]]!=cf.second) range=false;
            if(k>=3){
                uint64_t extra=0;
                for(int i=2+k;__builtin_popcountll(board|extra)<5;i++) extra|=1ULL<<d[i];
                uint64_t extra2=apply_perm(extra,p);
                if(eval7(hole|board|extra)!=eval7(h2|b2|extra2)) strength=false;
            }
        }
        check(names[k]+": 200k random spots, a random suit swap gives the same index",same);
        check(names[k]+": every index is in range and points back to its own canonical form",range);
        check(names[k]+": suit swaps never change hand strength (eval7 same)",strength);

        vector<int> sizes(25,0);
        for(auto &w:iso.weight) for(auto x:w) sizes[x]++;
        cout<<"  orbit sizes:";
        for(int s=1;s<=24;s++) if(sizes[s]) cout<<"  "<<s<<"x"<<sizes[s];
        cout<<"\n";
    }

    if(!river){
        Iso pre;
        pre.build(0,true);
        uint64_t aks=(1ULL<<12)|(1ULL<<11);
        uint64_t akh=(1ULL<<(26+12))|(1ULL<<(26+11));
        uint64_t ako=(1ULL<<12)|(1ULL<<(13+11));
        check("preflop: AcKc and AhKh are the same class, AKo is a different one",pre.index(aks,0)==pre.index(akh,0)&&pre.index(aks,0)!=pre.index(ako,0));
    }

    cout<<"\npassed "<<passed<<", failed "<<failed<<"\n";
    return 0;
}
