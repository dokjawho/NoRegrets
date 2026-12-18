#pragma once
#include "hand_eval.hpp"
#include <random>
#include <algorithm>

string card_str(int c){
    string s="";
    s+=RANKS[c%13];
    s+=SUITS[c/13];
    return s;
}

struct Legal{
    bool can_fold=false,can_check=false,can_call=false,can_raise=false;
    int call_amt=0;
    int min_to=0,max_to=0;
};

struct Game{
    int n;
    int sb,bb;
    vector<int> starts;
    int button=0;
    vector<int> stack,street_in,hand_in;
    vector<bool> folded,allin,acted;
    vector<vector<int>> hole;
    vector<int> board;
    int street=0;
    int to_act=0;
    int bet=0;
    int last_raise=0;
    bool done=false,showdown=false;
    string history;
    mt19937 rng;

    Game(int players,int stk,int s_b,int b_b,unsigned seed){
        n=players;
        sb=s_b;
        bb=b_b;
        starts.assign(n,stk);
        rng.seed(seed);
    }

    int next_active(int s){
        for(int i=1;i<=n;i++){
            int p=(s+i)%n;
            if(!folded[p]&&!allin[p]) return p;
        }
        return -1;
    }

    void post(int p,int amt){
        if(amt>stack[p]) amt=stack[p];
        stack[p]-=amt;
        street_in[p]+=amt;
        hand_in[p]+=amt;
        if(stack[p]==0) allin[p]=true;
    }

    int sb_seat(){
        if(n==2) return button;
        return (button+1)%n;
    }

    int bb_seat(){
        if(n==2) return (button+1)%n;
        return (button+2)%n;
    }

    void new_hand(){
        stack=starts;
        street_in.assign(n,0);
        hand_in.assign(n,0);
        folded.assign(n,false);
        allin.assign(n,false);
        acted.assign(n,false);
        hole.assign(n,vector<int>());
        board.clear();

        vector<int> deck(52);
        for(int i=0;i<52;i++) deck[i]=i;
        shuffle(deck.begin(),deck.end(),rng);
        int k=0;
        for(int p=0;p<n;p++){
            hole[p].push_back(deck[k++]);
            hole[p].push_back(deck[k++]);
        }
        for(int i=0;i<5;i++) board.push_back(deck[k++]);

        street=0;
        done=false;
        showdown=false;
        history="";
        post(sb_seat(),sb);
        post(bb_seat(),bb);
        bet=bb;
        last_raise=bb;
        if(n==2&&!allin[sb_seat()]) to_act=sb_seat();
        else to_act=next_active(bb_seat());
    }

    int others_can_act(int p){
        int c=0;
        for(int i=0;i<n;i++){
            if(i!=p&&!folded[i]&&!allin[i]) c++;
        }
        return c;
    }

    Legal legal(){
        Legal L;
        int p=to_act;
        int tc=bet-street_in[p];
        L.max_to=street_in[p]+stack[p];
        if(tc>0){
            L.can_fold=true;
            L.can_call=true;
            L.call_amt=min(tc,stack[p]);
        }
        else L.can_check=true;
        L.min_to=bet+last_raise;
        if(L.min_to>L.max_to) L.min_to=L.max_to;
        if(L.max_to>bet&&!acted[p]&&others_can_act(p)>0) L.can_raise=true;
        return L;
    }

    int count_in(){
        int c=0;
        for(int i=0;i<n;i++){
            if(!folded[i]) c++;
        }
        return c;
    }

    bool round_over(){
        for(int i=0;i<n;i++){
            if(folded[i]||allin[i]) continue;
            if(!acted[i]||street_in[i]<bet) return false;
        }
        return true;
    }

    void next_street(bool betting){
        street++;
        if(betting) history+="/";
        for(int i=0;i<n;i++){
            street_in[i]=0;
            acted[i]=false;
        }
        bet=0;
        last_raise=bb;
        to_act=next_active(button);
    }

    bool apply(char type,int to){
        if(done) return false;
        int p=to_act;
        Legal L=legal();
        if(type=='f'){
            if(!L.can_fold) return false;
            folded[p]=true;
            history+="f";
        }
        else if(type=='k'){
            if(!L.can_check) return false;
            history+="k";
        }
        else if(type=='c'){
            if(!L.can_call) return false;
            post(p,L.call_amt);
            history+="c";
        }
        else if(type=='b'){
            if(!L.can_raise||to<L.min_to||to>L.max_to) return false;
            int raise=to-bet;
            post(p,to-street_in[p]);
            if(raise>=last_raise){
                last_raise=raise;
                for(int i=0;i<n;i++) acted[i]=false;
            }
            bet=to;
            history+="b"+to_string(to);
        }
        else return false;
        acted[p]=true;

        if(count_in()==1){
            done=true;
            return true;
        }
        if(!round_over()){
            to_act=next_active(p);
            return true;
        }
        while(true){
            if(street==3){
                done=true;
                showdown=true;
                return true;
            }
            int can_act=0;
            for(int i=0;i<n;i++){
                if(!folded[i]&&!allin[i]) can_act++;
            }
            next_street(can_act>=2);
            if(can_act>=2) return true;
        }
    }

    bool apply(char type){
        return apply(type,0);
    }

    vector<int> payout(){
        vector<int> won(n,0);
        if(!done) return won;
        if(count_in()==1){
            int w=0;
            for(int i=0;i<n;i++){
                if(!folded[i]) w=i;
            }
            won[w]=pot();
            return won;
        }
        uint64_t bm=0;
        for(int i=0;i<5;i++) bm|=1ULL<<board[i];
        vector<int> score(n,-1);
        for(int i=0;i<n;i++){
            if(!folded[i]) score[i]=eval7(bm|(1ULL<<hole[i][0])|(1ULL<<hole[i][1]));
        }
        vector<int> levels;
        for(int i=0;i<n;i++) levels.push_back(hand_in[i]);
        sort(levels.begin(),levels.end());
        levels.erase(unique(levels.begin(),levels.end()),levels.end());
        int prev=0;
        int carry=0;
        for(int L:levels){
            int amt=carry;
            for(int i=0;i<n;i++) amt+=min(hand_in[i],L)-min(hand_in[i],prev);
            prev=L;
            int best=-1;
            for(int i=0;i<n;i++){
                if(!folded[i]&&hand_in[i]>=L&&score[i]>best) best=score[i];
            }
            if(best<0){
                carry=amt;
                continue;
            }
            carry=0;
            vector<int> w;
            for(int k=1;k<=n;k++){
                int i=(button+k)%n;
                if(!folded[i]&&hand_in[i]>=L&&score[i]==best) w.push_back(i);
            }
            int share=amt/w.size();
            int odd=amt%w.size();
            for(int j=0;j<(int)w.size();j++){
                won[w[j]]+=share;
                if(j<odd) won[w[j]]++;
            }
        }
        return won;
    }

    vector<int> net(){
        vector<int> won=payout();
        vector<int> r(n);
        for(int i=0;i<n;i++) r[i]=won[i]-hand_in[i];
        return r;
    }

    int visible(){
        vector<int> v={0,3,4,5};
        return v[street];
    }

    string show(){
        vector<string> st={"preflop","flop","turn","river"};
        string s=st[street]+"  pot "+to_string(pot())+"  bet "+to_string(bet)+"  to act: seat "+to_string(to_act)+"  board ";
        for(int i=0;i<visible();i++) s+=card_str(board[i]);
        s+="  history "+history+"\n";
        for(int p=0;p<n;p++){
            s+="  seat "+to_string(p)+" "+card_str(hole[p][0])+card_str(hole[p][1])+"  stack "+to_string(stack[p])+"  in "+to_string(street_in[p]);
            if(p==button) s+="  (button)";
            if(folded[p]) s+="  folded";
            if(allin[p]) s+="  all-in";
            s+="\n";
        }
        return s;
    }

    int pot(){
        int t=0;
        for(int p=0;p<n;p++) t+=hand_in[p];
        return t;
    }
};
