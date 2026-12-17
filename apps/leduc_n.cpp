#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <random>
using namespace std;

const int N=13;
string RANKS=string("23456789TJQKA").substr(13-N);

struct Node{
    vector<double> regret_sum;
    vector<double> strategy_sum;
    vector<double> delta;

    void init(int n){
        if(regret_sum.size()==0){
            regret_sum.assign(n,0);
            strategy_sum.assign(n,0);
            delta.assign(n,0);
        }
    }

    vector<double> get_strategy(double reach){
        int n=regret_sum.size();
        vector<double> s(n,0);
        double total=0;
        for(int i=0;i<n;i++){
            if(regret_sum[i]>0) s[i]=regret_sum[i];
            else s[i]=0;
            total+=s[i];
        }
        for(int i=0;i<n;i++){
            if(total>0) s[i]=s[i]/total;
            else s[i]=1.0/n;
            strategy_sum[i]+=reach*s[i];
        }
        return s;
    }

    vector<double> get_average_strategy(){
        int n=strategy_sum.size();
        vector<double> avg(n,1.0/n);
        double total=0;
        for(int i=0;i<n;i++) total+=strategy_sum[i];
        if(total>0){
            for(int i=0;i<n;i++) avg[i]=strategy_sum[i]/total;
        }
        return avg;
    }
};

map<string,Node> nodes;
int mode=0;
int T=1;
double cw=1;

struct Info{
    int round=0;
    int player=0;
    int c[2]={1,1};
    int raises=0;
    bool folded=false;
    int folder=-1;
    bool round_over=false;
    bool showdown=false;
};

Info get_info(string h){
    Info s;
    int acted=0;
    for(char ch:h){
        if(ch=='/'){
            s.round=1;
            s.raises=0;
            s.player=0;
            s.round_over=false;
            acted=0;
            continue;
        }
        int bet=2;
        if(s.round==1) bet=4;
        int p=s.player;
        if(ch=='f'){
            s.folded=true;
            s.folder=p;
            return s;
        }
        if(ch=='c'){
            s.c[p]=s.c[1-p];
            acted++;
            if(acted>=2){
                s.round_over=true;
                if(s.round==1) s.showdown=true;
            }
        }
        if(ch=='r'){
            s.c[p]=s.c[1-p]+bet;
            s.raises++;
            acted++;
        }
        s.player=1-p;
    }
    return s;
}

bool is_terminal(Info &s){
    if(s.folded||s.showdown) return true;
    return false;
}

int strength(int card,int pub){
    if(card==pub) return N+card;
    return card;
}

double payoff0(vector<int> &cards,Info &s){
    if(s.folded){
        if(s.folder==0) return -s.c[0];
        return s.c[1];
    }
    int a=strength(cards[0],cards[2]);
    int b=strength(cards[1],cards[2]);
    if(a>b) return s.c[1];
    if(a<b) return -s.c[0];
    return 0;
}

string legal(Info &s){
    string acts="";
    if(s.c[0]!=s.c[1]) acts+='f';
    acts+='c';
    if(s.raises<2) acts+='r';
    return acts;
}

string get_key(vector<int> &cards,string h,Info &s){
    string k(1,RANKS[cards[s.player]]);
    if(s.round==1) k+=RANKS[cards[2]];
    return k+":"+h;
}

double cfr(vector<int> &cards,string h,double p0,double p1,int upd){
    Info s=get_info(h);
    if(is_terminal(s)) return payoff0(cards,s);
    if(s.round_over&&s.round==0) return cfr(cards,h+"/",p0,p1,upd);

    int player=s.player;
    string acts=legal(s);
    int n=acts.size();
    Node &node=nodes[get_key(cards,h,s)];
    node.init(n);

    double my,opp;
    if(player==0){
        my=p0;
        opp=p1;
    }
    else{
        my=p1;
        opp=p0;
    }

    bool updating=(upd==-1||upd==player);
    double w=1;
    if(mode==1||mode==2) w=T;
    vector<double> strat;
    if(updating) strat=node.get_strategy(my*w);
    else strat=node.get_strategy(0);

    vector<double> util(n,0);
    double node_util=0;
    for(int a=0;a<n;a++){
        string nxt=h+acts[a];
        double v;
        if(player==0) v=cfr(cards,nxt,p0*strat[a],p1,upd);
        else v=cfr(cards,nxt,p0,p1*strat[a],upd);
        if(player==1) v=-v;
        util[a]=v;
        node_util+=strat[a]*v;
    }

    if(updating){
        for(int a=0;a<n;a++){
            node.delta[a]+=cw*opp*(util[a]-node_util);
        }
    }

    if(player==0) return node_util;
    return -node_util;
}

void apply_regrets(){
    for(auto &x:nodes){
        int n=x.second.regret_sum.size();
        for(int a=0;a<n;a++){
            double r=x.second.delta[a];
            if(mode==2) r=r*T;
            x.second.regret_sum[a]+=r;
            if(mode==1&&x.second.regret_sum[a]<0) x.second.regret_sum[a]=0;
            x.second.delta[a]=0;
        }
    }
}

void discount(){
    double pos=pow(T,1.5)/(pow(T,1.5)+1);
    double neg=0.5;
    double st=pow((double)T/(T+1),2);
    for(auto &x:nodes){
        int n=x.second.regret_sum.size();
        for(int a=0;a<n;a++){
            if(x.second.regret_sum[a]>0) x.second.regret_sum[a]*=pos;
            else x.second.regret_sum[a]*=neg;
            x.second.strategy_sum[a]*=st;
        }
    }
}

vector<vector<int>> deals;
vector<double> dw;
double W=0;

void make_deals(){
    for(int a=0;a<N;a++){
        for(int b=0;b<N;b++){
            for(int c=0;c<N;c++){
                if(a==b&&b==c) continue;
                double w=8;
                if(a==b||a==c||b==c) w=4;
                deals.push_back({a,b,c});
                dw.push_back(w);
                W+=w;
            }
        }
    }
}

vector<double> avg_strat(string k,int n){
    auto it=nodes.find(k);
    if(it==nodes.end()||(int)it->second.strategy_sum.size()!=n) return vector<double>(n,1.0/n);
    return it->second.get_average_strategy();
}

double ev(vector<int> &cards,string h){
    Info s=get_info(h);
    if(is_terminal(s)) return payoff0(cards,s);
    if(s.round_over&&s.round==0) return ev(cards,h+"/");
    string acts=legal(s);
    vector<double> st=avg_strat(get_key(cards,h,s),acts.size());
    double v=0;
    for(int a=0;a<(int)acts.size();a++) v+=st[a]*ev(cards,h+acts[a]);
    return v;
}

double game_value(){
    double total=0;
    for(int i=0;i<(int)deals.size();i++) total+=dw[i]*ev(deals[i],"");
    return total/W;
}

bool uniform=false;

vector<double> opp_strat(string k,int n){
    if(uniform) return vector<double>(n,1.0/n);
    return avg_strat(k,n);
}

map<string,vector<vector<int>>> w_cards;
map<string,vector<string>> w_hist;
map<string,vector<double>> w_prob;
map<string,int> br_act;

void collect(vector<int> &cards,string h,int br,double reach){
    Info s=get_info(h);
    if(is_terminal(s)) return;
    if(s.round_over&&s.round==0){
        collect(cards,h+"/",br,reach);
        return;
    }
    string acts=legal(s);
    string k=get_key(cards,h,s);
    if(s.player==br){
        w_cards[k].push_back(cards);
        w_hist[k].push_back(h);
        w_prob[k].push_back(reach);
        for(int a=0;a<(int)acts.size();a++) collect(cards,h+acts[a],br,reach);
    }
    else{
        vector<double> st=opp_strat(k,acts.size());
        for(int a=0;a<(int)acts.size();a++) collect(cards,h+acts[a],br,reach*st[a]);
    }
}

double br_val(vector<int> &cards,string h,int br){
    Info s=get_info(h);
    if(is_terminal(s)){
        double u=payoff0(cards,s);
        if(br==0) return u;
        return -u;
    }
    if(s.round_over&&s.round==0) return br_val(cards,h+"/",br);
    string acts=legal(s);
    string k=get_key(cards,h,s);
    if(s.player==br){
        int a=br_act[k];
        return br_val(cards,h+acts[a],br);
    }
    vector<double> st=opp_strat(k,acts.size());
    double v=0;
    for(int a=0;a<(int)acts.size();a++) v+=st[a]*br_val(cards,h+acts[a],br);
    return v;
}

double best_response(int br){
    w_cards.clear();
    w_hist.clear();
    w_prob.clear();
    br_act.clear();
    for(int i=0;i<(int)deals.size();i++) collect(deals[i],"",br,dw[i]/W);

    vector<pair<int,string>> order;
    for(auto &x:w_hist) order.push_back({-(int)x.second[0].size(),x.first});
    sort(order.begin(),order.end());

    for(auto &o:order){
        string k=o.second;
        Info s=get_info(w_hist[k][0]);
        string acts=legal(s);
        double best=-1e18;
        int best_a=0;
        for(int a=0;a<(int)acts.size();a++){
            double val=0;
            for(int i=0;i<(int)w_hist[k].size();i++){
                val+=w_prob[k][i]*br_val(w_cards[k][i],w_hist[k][i]+acts[a],br);
            }
            if(val>best){
                best=val;
                best_a=a;
            }
        }
        br_act[k]=best_a;
    }

    double total=0;
    for(int i=0;i<(int)deals.size();i++) total+=dw[i]*br_val(deals[i],"",br);
    return total/W;
}

double exploitability(){
    return (best_response(0)+best_response(1))/2;
}

mt19937 rng(42);

double mccfr(vector<int> &cards,string h,int trav){
    Info s=get_info(h);
    if(is_terminal(s)){
        double u=payoff0(cards,s);
        if(trav==0) return u;
        return -u;
    }
    if(s.round_over&&s.round==0) return mccfr(cards,h+"/",trav);

    string acts=legal(s);
    int n=acts.size();
    Node &node=nodes[get_key(cards,h,s)];
    node.init(n);
    vector<double> strat=node.get_strategy(0);

    if(s.player==trav){
        vector<double> util(n,0);
        double node_util=0;
        for(int a=0;a<n;a++){
            util[a]=mccfr(cards,h+acts[a],trav);
            node_util+=strat[a]*util[a];
        }
        for(int a=0;a<n;a++){
            node.regret_sum[a]+=util[a]-node_util;
        }
        return node_util;
    }

    for(int a=0;a<n;a++) node.strategy_sum[a]+=strat[a];
    discrete_distribution<int> d(strat.begin(),strat.end());
    int a=d(rng);
    return mccfr(cards,h+acts[a],trav);
}

int main(int argc,char **argv){
    make_deals();
    vector<string> names={"vanilla","cfrplus","linear","dcfr","mccfr"};
    if(argc>1){
        for(int i=0;i<5;i++){
            if(string(argv[1])==names[i]) mode=i;
        }
    }
    int iters=2000;
    if(mode==4) iters=20000000;
    if(argc>2) iters=stoi(argv[2]);
    cout<<fixed<<setprecision(4);
    cout<<"mode: "<<names[mode]<<"   iterations: "<<iters<<"   ranks: "<<RANKS<<"   rank deals: "<<deals.size()<<"\n";

    uniform=true;
    cout<<"uniform random exploitability "<<exploitability()<<"\n\n";
    uniform=false;

    ofstream csv("results/csv/leduc_n_"+names[mode]+".csv");
    csv<<"iter,exploitability,seconds\n";

    double train_sec=0;
    double next_log=1;
    long long next_print=1;
    discrete_distribution<int> pick(dw.begin(),dw.end());
    for(int it=1;it<=iters;it++){
        auto t0=chrono::steady_clock::now();
        T=it;
        if(mode==0){
            for(int i=0;i<(int)deals.size();i++){
                cw=dw[i];
                cfr(deals[i],"",1,1,-1);
            }
            apply_regrets();
        }
        else if(mode==4){
            for(int p=0;p<2;p++){
                mccfr(deals[pick(rng)],"",p);
            }
        }
        else{
            for(int p=0;p<2;p++){
                for(int i=0;i<(int)deals.size();i++){
                    cw=dw[i];
                    cfr(deals[i],"",1,1,p);
                }
                apply_regrets();
            }
        }
        if(mode==3) discount();
        train_sec+=chrono::duration<double>(chrono::steady_clock::now()-t0).count();

        if(it>=next_log||it==iters){
            double e=exploitability();
            csv<<it<<","<<scientific<<e<<fixed<<","<<train_sec<<"\n";
            next_log=max(next_log+1,next_log*1.2);
            if(it>=next_print||it==iters){
                while(next_print<=it) next_print*=10;
                cout<<"iter "<<setw(8)<<it<<"   train time "<<setw(7)<<train_sec<<"s   P1 value "<<game_value()<<"   exploitability "<<scientific<<e<<fixed<<"\n";
            }
        }
    }

    cout<<"\nround 1 strategy per card\n";
    cout<<"card   P1 open raise   P2 bet after check   P2 vs raise: fold   call    raise\n";
    for(int c=0;c<N;c++){
        string k(1,RANKS[c]);
        vector<double> a=avg_strat(k+":",2);
        vector<double> b=avg_strat(k+":c",2);
        vector<double> d=avg_strat(k+":r",3);
        cout<<"  "<<k<<"      "<<a[1]<<"          "<<b[1]<<"            "<<d[0]<<"   "<<d[1]<<"   "<<d[2]<<"\n";
    }

    cout<<"\ninfosets: "<<nodes.size()<<"\n";
    cout<<"P1 value "<<game_value()<<"   (N=3 should give about -0.0856)\n";
    cout<<"exploitability "<<scientific<<exploitability()<<fixed<<"\n";
    return 0;
}
