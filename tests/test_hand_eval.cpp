#include "../apps/hand_eval.hpp"
#include <chrono>
#include <iomanip>

int passed=0,failed=0;

void check(string name,bool ok){
    if(ok) passed++;
    else failed++;
    string res="FAIL";
    if(ok) res="ok  ";
    cout<<"  "<<res<<"  "<<name<<"\n";
}

int main(){
    cout<<"hand checks\n";
    int wheel=eval7(hand("Ah2c3d4s5h9cJd"));
    int six=eval7(hand("2c3d4s5h6h9cJd"));
    check("wheel is a straight: "+show(wheel),(wheel>>20)==4);
    check("6-high straight beats the wheel",six>wheel);

    int ak=eval7(hand("Ad7c4s9h2dAhKc"));
    int aq=eval7(hand("Ad7c4s9h2dAsQc"));
    check("pair of aces, K kicker beats Q kicker",ak>aq);

    int b1=eval7(hand("AsKsQdJcTh2c3d"));
    int b2=eval7(hand("AsKsQdJcTh4h5c"));
    check("board plays for both: split",b1==b2);

    int f6=eval7(hand("AhKh9h7h5h3h2c"));
    int f5=eval7(hand("AhKh9h7h5h4c2c"));
    check("6-card flush uses top 5: "+show(f6),f6==f5);

    int sf=eval7(hand("4h5h6h7h8h9hKc"));
    check("two straight flushes, takes the 9-high: "+show(sf),(sf>>20)==8&&((sf>>16)&15)==7);

    int fh=eval7(hand("KcKdKh9c9d9h2s"));
    check("two trips make kings full of nines: "+show(fh),(fh>>20)==6&&((fh>>16)&15)==11&&((fh>>12)&15)==7);

    int tp=eval7(hand("KcKd9c9d4c4d2s"));
    check("three pairs, third pair is the kicker: "+show(tp),(tp>>20)==2&&((tp>>8)&15)==2);

    int qd=eval7(hand("7c7d7h7s2c3dAh"));
    check("quads with ace kicker: "+show(qd),(qd>>20)==7&&((qd>>12)&15)==12);

    int st=eval7(hand("Ac2d3h4s5c6d7h"));
    check("7 in a row takes the 7-high: "+show(st),(st>>20)==4&&((st>>16)&15)==5);

    int worst_flush=eval7(hand("7h5h4h3h2hKcQd"));
    int best_straight=eval7(hand("AcKdQhJsTc2d3h"));
    check("worst flush beats best straight",worst_flush>best_straight);

    cout<<"passed "<<passed<<", failed "<<failed<<"\n\n";

    vector<long long> cnt(9,0);
    vector<long long> expect={23294460,58627800,31433400,6461620,6180020,4047644,3473184,224848,41584};
    auto t0=chrono::steady_clock::now();
    for(int a=0;a<52;a++){
        uint64_t ma=1ULL<<a;
        for(int b=a+1;b<52;b++){
            uint64_t mb=ma|(1ULL<<b);
            for(int c=b+1;c<52;c++){
                uint64_t mc=mb|(1ULL<<c);
                for(int d=c+1;d<52;d++){
                    uint64_t md=mc|(1ULL<<d);
                    for(int e=d+1;e<52;e++){
                        uint64_t me=md|(1ULL<<e);
                        for(int f=e+1;f<52;f++){
                            uint64_t mf=me|(1ULL<<f);
                            for(int g=f+1;g<52;g++){
                                cnt[eval7(mf|(1ULL<<g))>>20]++;
                            }
                        }
                    }
                }
            }
        }
    }
    double sec=chrono::duration<double>(chrono::steady_clock::now()-t0).count();

    long long total=0;
    bool all_ok=true;
    cout<<"all 7-card hands\n";
    for(int i=8;i>=0;i--){
        total+=cnt[i];
        string res="ok";
        if(cnt[i]!=expect[i]){
            res="WRONG";
            all_ok=false;
        }
        cout<<"  "<<left<<setw(16)<<CAT[i]<<right<<setw(11)<<cnt[i]<<"   expected "<<setw(11)<<expect[i]<<"   "<<res<<"\n";
    }
    cout<<"  total "<<total<<"   (should be 133784560)\n";
    if(all_ok) cout<<"all counts match\n";
    cout<<fixed<<setprecision(2)<<"time "<<sec<<"s   speed "<<total/sec/1e6<<" M hands/s\n";
    return 0;
}
