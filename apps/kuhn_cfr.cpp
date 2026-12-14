#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <iomanip>
using namespace std;

string CARDS="JQK";
string ACTIONS="pb";

struct Node{
    vector<double> regret_sum=vector<double>(2,0);
    vector<double> strategy_sum=vector<double>(2,0);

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

double cfr(vector<int> &cards,string h,double p0,double p1){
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
    vector<double> strat=node.get_strategy(my);

    vector<double> util(2,0);
    double node_util=0;
    for(int a=0;a<2;a++){
        string nxt=h+ACTIONS[a];
        if(player==0) util[a]=-cfr(cards,nxt,p0*strat[a],p1);
        else util[a]=-cfr(cards,nxt,p0,p1*strat[a]);
        node_util+=strat[a]*util[a];
    }

    for(int a=0;a<2;a++){
        node.regret_sum[a]+=opp*(util[a]-node_util);
    }
    return node_util;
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

int main(){
    int iters=100000;
    cout<<fixed<<setprecision(4);

    for(int it=1;it<=iters;it++){
        for(auto &d:deals) cfr(d,"",1,1);
        if(it==1||it==10||it==100||it==1000||it%10000==0){
            cout<<"iter "<<setw(7)<<it<<"   P1 value "<<game_value()<<"\n";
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
    return 0;
}
