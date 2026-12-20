#pragma once
#include "hand_eval.hpp"
#include <algorithm>

vector<vector<int>> PERMS;

int make_perms(){
    vector<int> p={0,1,2,3};
    do{
        PERMS.push_back(p);
    }while(next_permutation(p.begin(),p.end()));
    return 0;
}

int perms_ready=make_perms();

uint64_t apply_perm(uint64_t m,vector<int> &p){
    uint64_t r=0;
    for(int s=0;s<4;s++) r|=((m>>(13*s))&8191ULL)<<(13*p[s]);
    return r;
}

vector<uint64_t> canon_holes(){
    vector<uint64_t> v;
    for(int a=0;a<52;a++){
        for(int b=a+1;b<52;b++){
            uint64_t h=(1ULL<<a)|(1ULL<<b);
            uint64_t best=h;
            for(auto &p:PERMS) best=min(best,apply_perm(h,p));
            v.push_back(best);
        }
    }
    sort(v.begin(),v.end());
    v.erase(unique(v.begin(),v.end()),v.end());
    return v;
}

pair<uint64_t,uint64_t> canon(uint64_t hole,uint64_t board){
    uint64_t bh=~0ULL,bb=~0ULL;
    for(auto &p:PERMS){
        uint64_t h=apply_perm(hole,p);
        if(h>bh) continue;
        uint64_t b=apply_perm(board,p);
        if(h<bh||b<bb){
            bh=h;
            bb=b;
        }
    }
    return {bh,bb};
}

struct Iso{
    int k=0;
    bool keep=true;
    vector<uint64_t> holes;
    vector<vector<uint64_t>> boards;
    vector<vector<unsigned char>> weight;
    vector<long long> offset;
    long long total=0;
    long long raw=0;

    vector<int> stab_of(uint64_t h){
        vector<int> st;
        for(int i=0;i<24;i++){
            if(apply_perm(h,PERMS[i])==h) st.push_back(i);
        }
        return st;
    }

    void go(vector<int> &rest,int start,int left,uint64_t b,int cls,vector<int> &st){
        if(left==0){
            int fix=0;
            for(int i:st){
                uint64_t x=apply_perm(b,PERMS[i]);
                if(x<b) return;
                if(x==b) fix++;
            }
            total++;
            raw+=24/fix;
            if(keep){
                boards[cls].push_back(b);
                weight[cls].push_back(24/fix);
            }
            return;
        }
        for(int i=start;i<=(int)rest.size()-left;i++){
            go(rest,i+1,left-1,b|(1ULL<<rest[i]),cls,st);
        }
    }

    void build(int cards,bool store){
        k=cards;
        keep=store;
        holes=canon_holes();
        boards.assign(holes.size(),vector<uint64_t>());
        weight.assign(holes.size(),vector<unsigned char>());
        offset.assign(holes.size()+1,0);
        total=0;
        raw=0;
        for(int c=0;c<(int)holes.size();c++){
            offset[c]=total;
            vector<int> st=stab_of(holes[c]);
            vector<int> rest;
            for(int i=0;i<52;i++){
                if(!((holes[c]>>i)&1)) rest.push_back(i);
            }
            go(rest,0,k,0,c,st);
            if(keep){
                vector<pair<uint64_t,unsigned char>> v;
                for(int i=0;i<(int)boards[c].size();i++) v.push_back({boards[c][i],weight[c][i]});
                sort(v.begin(),v.end());
                for(int i=0;i<(int)v.size();i++){
                    boards[c][i]=v[i].first;
                    weight[c][i]=v[i].second;
                }
            }
        }
        offset[holes.size()]=total;
    }

    pair<int,long long> locate(uint64_t hole,uint64_t board){
        pair<uint64_t,uint64_t> cf=canon(hole,board);
        int c=lower_bound(holes.begin(),holes.end(),cf.first)-holes.begin();
        long long pos=lower_bound(boards[c].begin(),boards[c].end(),cf.second)-boards[c].begin();
        return {c,pos};
    }

    long long index(uint64_t hole,uint64_t board){
        pair<int,long long> l=locate(hole,board);
        return offset[l.first]+l.second;
    }
};
