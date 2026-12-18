#pragma once
#include "hand_eval.hpp"

vector<int> eq_rest;
long long eq_win,eq_tie,eq_lose;

void eq_go(int start,int left,uint64_t board,uint64_t h1,uint64_t h2){
    if(left==0){
        int a=eval7(h1|board);
        int b=eval7(h2|board);
        if(a>b) eq_win++;
        else if(a==b) eq_tie++;
        else eq_lose++;
        return;
    }
    for(int i=start;i<=(int)eq_rest.size()-left;i++){
        eq_go(i+1,left-1,board|(1ULL<<eq_rest[i]),h1,h2);
    }
}

vector<double> equity(uint64_t h1,uint64_t h2,uint64_t board){
    eq_rest.clear();
    uint64_t used=h1|h2|board;
    for(int c=0;c<52;c++){
        if(!((used>>c)&1)) eq_rest.push_back(c);
    }
    eq_win=0;
    eq_tie=0;
    eq_lose=0;
    eq_go(0,5-__builtin_popcountll(board),board,h1,h2);
    double t=eq_win+eq_tie+eq_lose;
    return {eq_win/t,eq_tie/t,eq_lose/t,t};
}
