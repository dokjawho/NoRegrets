#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <random>
#include <iomanip>
#include <algorithm>
#include <cmath>
using namespace std;

const int N=13;
string CARDS=string("23456789TJQKA").substr(13-N);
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

vector<vector<int>> make_deals(){
    vector<vector<int>> d;
    for(int i=0;i<N;i++){
        for(int j=0;j<N;j++){
            if(i!=j) d.push_back({i,j});
        }
    }
    return d;
}
vector<vector<int>> deals=make_deals();

double game_value(){
    double total=0;
    for(auto &d:deals) total+=ev(d,"");
    return total/deals.size();
}

string describe(string h,char a){
    bool facing=false;
    if(h.size()>0&&h.back()=='b') facing=true;
    if(a=='p'){
        if(facing) return "fold";
        return "check";
    }
    if(facing) return "call";
    return "bet";
}

void play(mt19937 &rng){
    cout<<"\nYou vs the bot. Deck: "<<CARDS<<" (left = weakest). Seats alternate each hand.\n";
    cout<<"Type p (check/fold) or b (bet/call), q to quit.\n";

    double total=0;
    int hands=0;
    vector<int> deck(N);
    for(int i=0;i<N;i++) deck[i]=i;

    while(true){
        int human=hands%2;
        shuffle(deck.begin(),deck.end(),rng);
        vector<int> cards={deck[0],deck[1]};
        string h="";

        cout<<"\n--- Hand "<<hands+1<<" --- You are P"<<human+1<<", your card: "<<CARDS[cards[human]]<<"\n";

        bool quit=false;
        while(!is_terminal(h)){
            int player=h.size()%2;
            char a;
            if(player==human){
                string in;
                while(true){
                    bool facing=false;
                    if(h.size()>0&&h.back()=='b') facing=true;
                    if(facing) cout<<"  Bot bet. p = fold, b = call: ";
                    else cout<<"  p = check, b = bet: ";
                    if(!(cin>>in)||in=="q"){
                        quit=true;
                        break;
                    }
                    if(in=="p"||in=="b") break;
                }
                if(quit) break;
                a=in[0];
                cout<<"  You "<<describe(h,a)<<"\n";
            }
            else{
                vector<double> s=nodes.at(get_key(cards,h)).get_average_strategy();
                discrete_distribution<int> d(s.begin(),s.end());
                a=ACTIONS[d(rng)];
                cout<<"  Bot "<<describe(h,a)<<"s\n";
            }
            h+=a;
        }
        if(quit) break;

        double res=payoff(cards,h);
        if((int)(h.size()%2)!=human) res=-res;
        total+=res;
        hands++;

        cout<<"  Bot had "<<CARDS[cards[1-human]];
        if(h=="bp"||h=="pbp") cout<<" (hand ended by fold)";
        cout<<". You ";
        if(res>0) cout<<"win ";
        else cout<<"lose ";
        cout<<abs(res)<<"\n";
        cout<<"  Total after "<<hands<<" hands: "<<showpos<<total<<noshowpos;
        cout<<"  ("<<showpos<<total/hands<<noshowpos<<" per hand)\n";
    }

    if(hands>0){
        cout<<"\nFinal: "<<showpos<<total<<noshowpos<<" chips over "<<hands<<" hands (";
        cout<<showpos<<total/hands<<noshowpos<<" per hand).\n";
        cout<<"With seats alternating, a perfect player breaks even (0 per hand) on average.\n";
    }
}

int main(int argc,char **argv){
    int iters=100000;
    bool play_mode=false;
    if(argc>1&&string(argv[1])=="play") play_mode=true;
    cout<<fixed<<setprecision(4);
    if(play_mode) cout<<"Training the bot ("<<iters<<" iterations)...\n";

    for(int it=1;it<=iters;it++){
        for(auto &d:deals) cfr(d,"",1,1);
        if(!play_mode){
            if(it==1||it==10||it==100||it==1000||it%10000==0){
                cout<<"iter "<<setw(7)<<it<<"   P1 value "<<game_value()<<"\n";
            }
        }
    }

    if(play_mode){
        mt19937 rng(random_device{}());
        play(rng);
        return 0;
    }

    cout<<"\nProbability of b (bet / call) per card\n";
    cout<<"card   P1 open bet   P2 bet after check   P2 call vs bet   P1 call after check-bet\n";
    for(int c=0;c<N;c++){
        string k(1,CARDS[c]);
        cout<<"  "<<k;
        cout<<"       "<<nodes[k].get_average_strategy()[1];
        cout<<"          "<<nodes[k+"p"].get_average_strategy()[1];
        cout<<"            "<<nodes[k+"b"].get_average_strategy()[1];
        cout<<"          "<<nodes[k+"pb"].get_average_strategy()[1]<<"\n";
    }
    cout<<"\nP1 value "<<game_value()<<"\n";
    return 0;
}
