#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

string RANKS="23456789TJQKA";
string SUITS="cdhs";
vector<string> CAT={"high card","pair","two pair","trips","straight","flush","full house","quads","straight flush"};
vector<int> SLOTS={5,4,3,3,1,5,2,2,1};
vector<int> straight_top(8192,-1);

int build_tables(){
    for(int m=0;m<8192;m++){
        for(int top=12;top>=4;top--){
            int need=31<<(top-4);
            if((m&need)==need){
                straight_top[m]=top;
                break;
            }
        }
        int wheel=(1<<12)|15;
        if(straight_top[m]==-1&&(m&wheel)==wheel) straight_top[m]=3;
    }
    return 0;
}

int tables_ready=build_tables();

int hi(int m){
    return 31-__builtin_clz(m);
}

int topk(int m,int k){
    int v=0;
    for(int r=12;r>=0&&k>0;r--){
        if((m>>r)&1){
            v=v*16+r;
            k--;
        }
    }
    return v;
}

int eval7(uint64_t h){
    int sm[4];
    for(int s=0;s<4;s++) sm[s]=(h>>(13*s))&8191;

    for(int s=0;s<4;s++){
        if(__builtin_popcount(sm[s])>=5){
            int st=straight_top[sm[s]];
            if(st>=0) return (8<<20)|(st<<16);
            return (5<<20)|topk(sm[s],5);
        }
    }

    int any=sm[0]|sm[1]|sm[2]|sm[3];
    int m4=0,m3=0,m2=0;
    for(int r=0;r<13;r++){
        int c=((sm[0]>>r)&1)+((sm[1]>>r)&1)+((sm[2]>>r)&1)+((sm[3]>>r)&1);
        if(c==4) m4|=1<<r;
        else if(c==3) m3|=1<<r;
        else if(c==2) m2|=1<<r;
    }

    if(m4){
        int q=hi(m4);
        return (7<<20)|(q<<16)|(topk(any&~(1<<q),1)<<12);
    }
    if(m3){
        int t=hi(m3);
        int rest=(m3&~(1<<t))|m2;
        if(rest) return (6<<20)|(t<<16)|(hi(rest)<<12);
    }
    int st=straight_top[any];
    if(st>=0) return (4<<20)|(st<<16);
    if(m3){
        int t=hi(m3);
        return (3<<20)|(t<<16)|(topk(any&~(1<<t),2)<<8);
    }
    if(__builtin_popcount(m2)>=2){
        int p1=hi(m2);
        int p2=hi(m2&~(1<<p1));
        return (2<<20)|(p1<<16)|(p2<<12)|(topk(any&~(1<<p1)&~(1<<p2),1)<<8);
    }
    if(m2){
        int p=hi(m2);
        return (1<<20)|(p<<16)|(topk(any&~(1<<p),3)<<4);
    }
    return topk(any,5);
}

uint64_t hand(string s){
    uint64_t m=0;
    for(int i=0;i+1<(int)s.size();i+=2){
        int r=RANKS.find(s[i]);
        int su=SUITS.find(s[i+1]);
        m|=1ULL<<(su*13+r);
    }
    return m;
}

string show(int v){
    string s=CAT[v>>20]+" [";
    for(int i=4;i>4-SLOTS[v>>20];i--){
        s+=RANKS[(v>>(4*i))&15];
    }
    return s+"]";
}
