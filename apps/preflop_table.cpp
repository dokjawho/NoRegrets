#include "hand_eval.hpp"
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <algorithm>

struct Cls{
    string name;
    int c1,c2;
    double win=0,tie=0,lose=0;
};

vector<Cls> classes;
atomic<int> next_cls(0);
mutex print_mu;
int done_cnt=0;
chrono::steady_clock::time_point t_start;

void make_classes(){
    for(int r=12;r>=0;r--){
        Cls c;
        c.name=string(1,RANKS[r])+RANKS[r];
        c.c1=0*13+r;
        c.c2=1*13+r;
        classes.push_back(c);
    }
    for(int a=12;a>=0;a--){
        for(int b=a-1;b>=0;b--){
            Cls s;
            s.name=string(1,RANKS[a])+RANKS[b]+"s";
            s.c1=0*13+a;
            s.c2=0*13+b;
            classes.push_back(s);
            Cls o;
            o.name=string(1,RANKS[a])+RANKS[b]+"o";
            o.c1=0*13+a;
            o.c2=1*13+b;
            classes.push_back(o);
        }
    }
}

void solve(Cls &c){
    uint64_t hero=(1ULL<<c.c1)|(1ULL<<c.c2);
    vector<int> rest;
    for(int i=0;i<52;i++){
        if(i!=c.c1&&i!=c.c2) rest.push_back(i);
    }
    int m=rest.size();
    long long w=0,t=0,l=0;
    vector<int> left;
    for(int a=0;a<m;a++){
        for(int b=a+1;b<m;b++){
            for(int d=b+1;d<m;d++){
                for(int e=d+1;e<m;e++){
                    for(int f=e+1;f<m;f++){
                        uint64_t board=(1ULL<<rest[a])|(1ULL<<rest[b])|(1ULL<<rest[d])|(1ULL<<rest[e])|(1ULL<<rest[f]);
                        int hs=eval7(hero|board);
                        left.clear();
                        for(int i=0;i<m;i++){
                            if(i!=a&&i!=b&&i!=d&&i!=e&&i!=f) left.push_back(rest[i]);
                        }
                        int k=left.size();
                        for(int x=0;x<k;x++){
                            uint64_t bx=board|(1ULL<<left[x]);
                            for(int y=x+1;y<k;y++){
                                int os=eval7(bx|(1ULL<<left[y]));
                                if(hs>os) w++;
                                else if(hs==os) t++;
                                else l++;
                            }
                        }
                    }
                }
            }
        }
    }
    double tot=w+t+l;
    c.win=w/tot;
    c.tie=t/tot;
    c.lose=l/tot;
}

void worker(int limit){
    while(true){
        int i=next_cls++;
        if(i>=limit) return;
        solve(classes[i]);
        lock_guard<mutex> g(print_mu);
        done_cnt++;
        double sec=chrono::duration<double>(chrono::steady_clock::now()-t_start).count();
        double eta=sec/done_cnt*(limit-done_cnt);
        cout<<fixed<<setprecision(2)<<"  "<<setw(3)<<done_cnt<<"/"<<limit<<"  "<<setw(4)<<classes[i].name<<"  equity "<<setw(6)<<100*(classes[i].win+classes[i].tie/2)<<"%   "<<setw(7)<<sec<<"s elapsed   about "<<setw(6)<<eta/60<<" min left"<<endl;
    }
}

int main(int argc,char **argv){
    int threads=4;
    if(argc>1) threads=stoi(argv[1]);
    make_classes();
    int limit=classes.size();
    if(argc>2) limit=min(limit,stoi(argv[2]));
    cout<<"preflop all-in equity vs a random hand, exact, "<<limit<<" hand types, "<<threads<<" threads\n";

    t_start=chrono::steady_clock::now();
    vector<thread> pool;
    for(int i=0;i<threads;i++) pool.push_back(thread(worker,limit));
    for(auto &th:pool) th.join();
    double sec=chrono::duration<double>(chrono::steady_clock::now()-t_start).count();

    vector<Cls> res(classes.begin(),classes.begin()+limit);
    sort(res.begin(),res.end(),[](Cls &a,Cls &b){
        return a.win+a.tie/2>b.win+b.tie/2;
    });

    string out="results/csv/preflop_vs_random.csv";
    if(limit<(int)classes.size()) out="results/csv/preflop_vs_random_partial.csv";
    ofstream csv(out);
    csv<<"rank,hand,win,tie,lose,equity\n";
    for(int i=0;i<(int)res.size();i++){
        csv<<i+1<<","<<res[i].name<<","<<setprecision(6)<<res[i].win<<","<<res[i].tie<<","<<res[i].lose<<","<<res[i].win+res[i].tie/2<<"\n";
    }

    cout<<fixed<<setprecision(2)<<"\nranking\n";
    for(int i=0;i<(int)res.size();i++){
        if(i<10||i>=(int)res.size()-5){
            cout<<"  "<<setw(3)<<i+1<<"  "<<setw(4)<<res[i].name<<"  win "<<setw(6)<<100*res[i].win<<"%  tie "<<setw(5)<<100*res[i].tie<<"%  equity "<<setw(6)<<100*(res[i].win+res[i].tie/2)<<"%\n";
        }
        else if(i==10) cout<<"  ...\n";
    }
    cout<<"\ndone in "<<sec/60<<" min, saved "<<out<<"\n";
    return 0;
}
