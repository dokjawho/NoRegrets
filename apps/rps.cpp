#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <iomanip>
using namespace std;

vector<string> names={"Rock","Paper","Scissors"};

int utility(int a,int b){
    int d=(a-b+3)%3;
    if(d==0) return 0;
    if(d==1) return 1;
    return -1;
}

struct Player{
    vector<double> regret_sum=vector<double>(3,0);
    vector<double> strategy_sum=vector<double>(3,0);

    vector<double> current_strategy(){
        vector<double> s(3,0);
        double total=0;
        for(int i=0;i<3;i++){
            if(regret_sum[i]>0) s[i]=regret_sum[i];
            else s[i]=0;
            total+=s[i];
        }
        for(int i=0;i<3;i++){
            if(total>0) s[i]=s[i]/total;
            else s[i]=1.0/3;
        }
        return s;
    }

    vector<double> get_strategy(){
        vector<double> s=current_strategy();
        for(int i=0;i<3;i++) strategy_sum[i]+=s[i];
        return s;
    }

    vector<double> get_average_strategy(){
        vector<double> avg(3,0);
        double total=0;
        for(int i=0;i<3;i++) total+=strategy_sum[i];
        for (int i=0;i<3;i++){
            if(total>0) avg[i]=strategy_sum[i]/total;
            else avg[i]=1.0/3;
        }
        return avg;
    }

    void update_regrets(int me,int opp){
        int got=utility(me,opp);
        for(int i=0;i<3;i++){
            regret_sum[i]+=utility(i,opp)-got;
        }
    }
};

int sample(vector<double> &s,mt19937 &rng){
    discrete_distribution<int> d(s.begin(),s.end());
    return d(rng);
}

void print(string label,vector<double> s){
    cout<<label;
    for(int i=0;i<3;i++) cout<<"  "<<names[i]<<" "<<s[i];
    cout<<"\n";
}

void train_vs_fixed(int iters,vector<double> opp,mt19937 &rng){
    Player p;
    for(int t=0;t<iters;t++){
        vector<double> s=p.get_strategy();
        int a=sample(s,rng);
        int b=sample(opp,rng);
        p.update_regrets(a,b);
    }
    cout<<"Stage A: vs fixed opponent (0.4, 0.3, 0.3), "<<iters<<" iterations\n";
    print("  average:",p.get_average_strategy());
}

void train_self_play(int iters,int every,mt19937 &rng){
    Player p1,p2;
    cout<<"Stage B: self-play, "<<iters<<" iterations\n";
    for(int t=0;t<iters;t++){
        vector<double> s1=p1.get_strategy();
        vector<double> s2=p2.get_strategy();
        int a1=sample(s1,rng);
        int a2=sample(s2,rng);
        p1.update_regrets(a1,a2);
        p2.update_regrets(a2,a1);
        if((t+1)%every==0){
            cout<<"  iter "<<setw(8)<<t+1<<"\n";
            print("    p1 current:",s1);
            print("    p1 average:",p1.get_average_strategy());
        }
    }
    cout<<"  final\n";
    print("    p1 average:",p1.get_average_strategy());
    print("    p2 average:",p2.get_average_strategy());
}

int main(){
    mt19937 rng(42);
    cout<<fixed<<setprecision(4);
    train_vs_fixed(1000000,{0.4,0.3,0.3},rng);
    cout<<"\n";
    train_self_play(1000000,100000,rng);
    return 0;
}
