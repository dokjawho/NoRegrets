#pragma once
#include "engine.hpp"

int card_from_str(string s){
    int r=RANKS.find(s[0]);
    int su=SUITS.find(s[1]);
    if(r<0||su<0||s.size()!=2) return -1;
    return su*13+r;
}

int client_seat(Game &g,int client_pos){
    if(client_pos==1) return g.sb_seat();
    return g.bb_seat();
}

string incr(char type,int to){
    if(type=='b') return "b"+to_string(to);
    return string(1,type);
}

string replay_error;

bool replay(Game &g,string s){
    replay_error="";
    int st=0;
    int i=0;
    while(i<(int)s.size()){
        char ch=s[i];
        if(ch=='/'){
            st++;
            if(g.street!=st){
                replay_error="'/' at position "+to_string(i)+" but the street is not over";
                return false;
            }
            i++;
            continue;
        }
        if(g.done){
            replay_error="action at position "+to_string(i)+" after the hand is over";
            return false;
        }
        if(g.street!=st){
            replay_error="missing '/' before position "+to_string(i);
            return false;
        }
        if(ch=='k'||ch=='c'||ch=='f'){
            if(!g.apply(ch)){
                replay_error="illegal '"+string(1,ch)+"' at position "+to_string(i);
                return false;
            }
            i++;
        }
        else if(ch=='b'){
            int j=i+1;
            int to=0;
            while(j<(int)s.size()&&isdigit(s[j])){
                to=to*10+(s[j]-'0');
                j++;
            }
            if(j==i+1){
                replay_error="'b' without an amount at position "+to_string(i);
                return false;
            }
            if(!g.apply('b',to)){
                replay_error="illegal b"+to_string(to)+" at position "+to_string(i);
                return false;
            }
            i=j;
        }
        else{
            replay_error="unknown character '"+string(1,ch)+"' at position "+to_string(i);
            return false;
        }
    }
    return true;
}
