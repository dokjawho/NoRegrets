#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <random>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <fstream>
using namespace std;

string CARDS="JQK";
string ACTIONS="pb";

struct Node{
    vector<double> regret_sum=vector<double>(2,0);
    vector<double> strategy_sum=vector<double>(2,0);
    vector<double> delta=vector<double>(2,0);

    vector<double> get_strategy(double reach){
        vector<double> s(2,0);
        double total=0;
        for(int i=0;i<2;i++){
            if(regret_sum[i]>0) s[i]=regret_sum[i];
            else s[i]=0;
            total+=s[i];
        }
        for(int i=0;i<2;i++){
            if(total>0) s[i]=s[i]/total;
            else s[i]=0.5;
            strategy_sum[i]+=reach*s[i];
        }
        return s;
    }

    vector<double> get_average_strategy(){
        vector<double> avg(2,0.5);
        double total=strategy_sum[0]+strategy_sum[1];
        if(total>0){
            for(int i=0;i<2;i++) avg[i]=strategy_sum[i]/total;
        }
        return avg;
    }
};

map<string,Node> nodes;
int mode=0;
int T=1;

bool is_terminal(string h){
    if(h=="pp"||h=="bp"||h=="bb"||h=="pbp"||h=="pbb") return true;
    return false;
}

double payoff(vector<int> &cards,string h){
    int player=h.size()%2;
    int opp=1-player;
    bool higher=cards[player]>cards[opp];
    if(h=="pp"){
        if(higher) return 1;
        return -1;
    }
    if(h=="bp"||h=="pbp") return 1;
    if(higher) return 2;
    return -2;
}

string get_key(vector<int> &cards,string h){
    int player=h.size()%2;
    return string(1,CARDS[cards[player]])+h;
}

double cfr(vector<int> &cards,string h,double p0,double p1,int upd){
    if(is_terminal(h)) return payoff(cards,h);

    int player=h.size()%2;
    Node &node=nodes[get_key(cards,h)];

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

    vector<double> util(2,0);
    double node_util=0;
    for(int a=0;a<2;a++){
        string nxt=h+ACTIONS[a];
        if(player==0) util[a]=-cfr(cards,nxt,p0*strat[a],p1,upd);
        else util[a]=-cfr(cards,nxt,p0,p1*strat[a],upd);
        node_util+=strat[a]*util[a];
    }

    if(updating){
        for(int a=0;a<2;a++){
            node.delta[a]+=opp*(util[a]-node_util);
        }
    }
    return node_util;
}

void apply_regrets(){
    for(auto &x:nodes){
        for(int a=0;a<2;a++){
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
        for(int a=0;a<2;a++){
            if(x.second.regret_sum[a]>0) x.second.regret_sum[a]*=pos;
            else x.second.regret_sum[a]*=neg;
            x.second.strategy_sum[a]*=st;
        }
    }
}

double ev(vector<int> &cards,string h){
    if(is_terminal(h)) return payoff(cards,h);
    vector<double> s=nodes.at(get_key(cards,h)).get_average_strategy();
    double v=0;
    for(int a=0;a<2;a++){
        v+=s[a]*(-ev(cards,h+ACTIONS[a]));
    }
    return v;
}

vector<vector<int>> deals={{0,1},{0,2},{1,0},{1,2},{2,0},{2,1}};

double game_value(){
    double total=0;
    for(auto &d:deals) total+=ev(d,"");
    return total/deals.size();
}

bool uniform=false;

vector<double> opp_strat(string k){
    if(uniform) return {0.5,0.5};
    return nodes[k].get_average_strategy();
}

map<string,vector<vector<int>>> w_cards;
map<string,vector<string>> w_hist;
map<string,vector<double>> w_prob;
map<string,int> br_act;

void collect(vector<int> &cards,string h,int br,double reach){
    if(is_terminal(h)) return;
    int player=h.size()%2;
    if(player==br){
        string k=get_key(cards,h);
        w_cards[k].push_back(cards);
        w_hist[k].push_back(h);
        w_prob[k].push_back(reach);
        for(int a=0;a<2;a++) collect(cards,h+ACTIONS[a],br,reach);
    }
    else{
        vector<double> s=opp_strat(get_key(cards,h));
        for(int a=0;a<2;a++) collect(cards,h+ACTIONS[a],br,reach*s[a]);
    }
}

double br_val(vector<int> &cards,string h,int br){
    if(is_terminal(h)){
        double p=payoff(cards,h);
        if((int)(h.size()%2)==br) return p;
        return -p;
    }
    int player=h.size()%2;
    if(player==br){
        int a=br_act[get_key(cards,h)];
        return br_val(cards,h+ACTIONS[a],br);
    }
    vector<double> s=opp_strat(get_key(cards,h));
    double v=0;
    for(int a=0;a<2;a++) v+=s[a]*br_val(cards,h+ACTIONS[a],br);
    return v;
}

double best_response(int br){
    w_cards.clear();
    w_hist.clear();
    w_prob.clear();
    br_act.clear();
    for(auto &d:deals) collect(d,"",br,1.0/deals.size());

    vector<pair<int,string>> order;
    for(auto &x:w_hist) order.push_back({-(int)x.second[0].size(),x.first});
    sort(order.begin(),order.end());

    for(auto &o:order){
        string k=o.second;
        double best=-1e18;
        int best_a=0;
        for(int a=0;a<2;a++){
            double val=0;
            for(int i=0;i<(int)w_hist[k].size();i++){
                val+=w_prob[k][i]*br_val(w_cards[k][i],w_hist[k][i]+ACTIONS[a],br);
            }
            if(val>best){
                best=val;
                best_a=a;
            }
        }
        br_act[k]=best_a;
    }

    double total=0;
    for(auto &d:deals) total+=br_val(d,"",br);
    return total/deals.size();
}

double exploitability(){
    return (best_response(0)+best_response(1))/2;
}

int main(int argc,char **argv){
    int iters=100000;
    vector<string> names={"vanilla","cfrplus","linear","dcfr"};
    if(argc>1){
        for(int i=0;i<4;i++){
            if(string(argv[1])==names[i]) mode=i;
        }
    }
    cout<<fixed<<setprecision(4);
    cout<<"mode: "<<names[mode]<<"\n";

    uniform=true;
    cout<<"uniform random exploitability "<<exploitability()<<"   (should be 0.4583)\n\n";
    uniform=false;

    ofstream csv("results/csv/kuhn_"+names[mode]+".csv");
    csv<<"iter,exploitability\n";
    
    for(int it=1;it<=iters;it++){
        T=it;
        if(mode==0){
            for(auto &d:deals) cfr(d,"",1,1,-1);
            apply_regrets();
        }
        else{
            for(int p=0;p<2;p++){
                for(auto &d:deals) cfr(d,"",1,1,p);
                apply_regrets();
            }
        }
        if(mode==3) discount();
        if(it<=10||(it<=100&&it%10==0)||(it<=1000&&it%100==0)||it%1000==0){
            csv<<it<<","<<scientific<<exploitability()<<fixed<<"\n";
        }
        if(it==1||it==10||it==100||it==1000||it%10000==0){
            cout<<"iter "<<setw(7)<<it<<"   P1 value "<<game_value()<<"   exploitability "<<scientific<<exploitability()<<fixed<<"\n";
        }
    }

    cout<<"\nAverage strategies (p = check/fold, b = bet/call)\n";
    for(auto &x:nodes){
        vector<double> s=x.second.get_average_strategy();
        cout<<"  "<<left<<setw(5)<<x.first<<right<<"  p "<<s[0]<<"   b "<<s[1]<<"\n";
    }

    double alpha=nodes["J"].get_average_strategy()[1];
    cout<<"\nCheck vs theory\n";
    cout<<"  P1 value          "<<game_value()<<"   (theory -0.0556)\n";
    cout<<"  alpha = J bet     "<<alpha<<"   (theory: anything in [0, 0.3333])\n";
    cout<<"  K bet             "<<nodes["K"].get_average_strategy()[1]<<"   (theory 3*alpha = "<<3*alpha<<")\n";
    cout<<"  Qpb call          "<<nodes["Qpb"].get_average_strategy()[1]<<"   (theory alpha + 1/3 = "<<alpha+1.0/3<<")\n";
    cout<<"  Qb call (P2)      "<<nodes["Qb"].get_average_strategy()[1]<<"   (theory 0.3333)\n";
    cout<<"  Jp bet  (P2)      "<<nodes["Jp"].get_average_strategy()[1]<<"   (theory 0.3333)\n";
    cout<<"  exploitability    "<<scientific<<exploitability()<<fixed<<"   (theory 0 at nash)\n";
    return 0;
}
