#include "engine.hpp"
#include <iomanip>
#include <sstream>

struct Abs{
    string name;
    vector<vector<double>> sizes;
    vector<int> cap;
};

Abs A;
vector<long long> nodes(4,0),acts(4,0);
long long terminals=0;
vector<long long> width(4,0);

vector<pair<char,int>> abstract_actions(Game &g,int raises){
    vector<pair<char,int>> v;
    Legal L=g.legal();
    if(L.can_fold) v.push_back({'f',0});
    if(L.can_check) v.push_back({'k',0});
    if(L.can_call) v.push_back({'c',0});
    if(L.can_raise&&raises<A.cap[g.street]){
        int p=g.to_act;
        int tc=g.bet-g.street_in[p];
        int pot_after=g.pot()+tc;
        vector<int> tos;
        for(double f:A.sizes[g.street]){
            int to=g.bet+(int)llround(f*pot_after);
            if(to<L.min_to) to=L.min_to;
            if(to>=L.max_to) to=L.max_to;
            tos.push_back(to);
        }
        tos.push_back(L.max_to);
        sort(tos.begin(),tos.end());
        tos.erase(unique(tos.begin(),tos.end()),tos.end());
        for(int to:tos) v.push_back({'b',to});
    }
    return v;
}

void dfs(Game &g,int raises,int street_seen){
    if(g.done){
        terminals++;
        return;
    }
    if(g.street!=street_seen) raises=0;
    vector<pair<char,int>> v=abstract_actions(g,raises);
    nodes[g.street]++;
    acts[g.street]+=v.size();
    for(auto &a:v){
        Game h=g;
        h.apply(a.first,a.second);
        int r=raises;
        if(a.first=='b') r++;
        dfs(h,r,g.street);
    }
}

void count(Abs a,vector<int> buckets){
    A=a;
    for(int s=0;s<4;s++){
        nodes[s]=0;
        acts[s]=0;
    }
    terminals=0;
    Game g(2,20000,50,100,1);
    g.new_hand();
    dfs(g,0,0);
    vector<string> st={"preflop","flop","turn","river"};
    cout<<"\n"<<a.name<<"\n"<<fixed<<setprecision(2);
    for(int s=0;s<4;s++){
        cout<<"  "<<setw(8)<<left<<st[s]<<right<<"  bet sizes {";
        for(int i=0;i<(int)a.sizes[s].size();i++){
            if(i) cout<<", ";
            cout<<a.sizes[s][i];
        }
        cout<<"} + all-in, max "<<a.cap[s]<<" raises   decision points "<<setw(10)<<nodes[s]<<"   avg actions "<<fixed<<setprecision(2)<<(double)acts[s]/max(1LL,nodes[s])<<"\n";
    }
    cout<<"  terminal betting lines: "<<terminals<<"\n";
    for(int b:buckets){
        long long inf=0,slots=0;
        for(int s=0;s<4;s++){
            long long bk=b;
            if(s==0) bk=169;
            inf+=nodes[s]*bk;
            slots+=acts[s]*bk;
        }
        double gb=slots*8.0/1e9;
        cout<<"  "<<setw(5)<<b<<" buckets:  "<<setw(14)<<inf<<" infosets   "<<setw(14)<<slots<<" action slots   RAM ~"<<setprecision(2)<<gb<<" GB"<<"\n";
    }
}

vector<double> parse_sizes(string s){
    vector<double> v;
    stringstream ss(s);
    string x;
    while(getline(ss,x,',')) v.push_back(stod(x));
    return v;
}

int main(int argc,char **argv){
    vector<int> buckets={200,500,1000};
    if(argc>=9){
        Abs c;
        c.name="custom";
        for(int s=0;s<4;s++){
            c.sizes.push_back(parse_sizes(argv[1+2*s]));
            c.cap.push_back(stoi(argv[2+2*s]));
        }
        count(c,buckets);
        return 0;
    }
    cout<<"heads-up, 20000 stacks, 50/100 blinds. bet sizes are fractions of the pot after calling\n";
    cout<<"RAM = action slots x 8 bytes (one float regret + one float strategy sum per action)\n";
    count({"small",{{1},{1},{1},{1}},{3,2,2,2}},buckets);
    count({"medium",{{0.5,1},{0.5,1},{0.5,1},{0.5,1}},{3,3,3,3}},buckets);
    count({"medium+",{{0.5,1,2},{0.33,0.75,1.5},{0.5,1,2},{0.5,1,2}},{4,3,3,3}},buckets);
    count({"big",{{0.5,1,2},{0.33,0.5,0.75,1,1.5},{0.5,0.75,1,1.5},{0.5,0.75,1,1.5,2}},{4,4,3,3}},buckets);
    return 0;
}
