#include "../apps/slumbot.hpp"

int passed=0,failed=0;

void check(string name,bool ok){
    if(ok) passed++;
    else failed++;
    string res="FAIL";
    if(ok) res="ok  ";
    cout<<"  "<<res<<"  "<<name<<"\n";
}

bool good(string s,Game &g){
    g.new_hand();
    return replay(g,s);
}

void bad(string s,string why){
    Game g(2,20000,50,100,1);
    g.new_hand();
    bool ok=replay(g,s);
    check("\""+s+"\" rejected ("+why+"): "+replay_error,!ok);
}

int main(){
    Game g(2,20000,50,100,1);

    cout<<"valid hands\n";
    check("b300c/kb400c/kk/b1000f replays",good("b300c/kb400c/kk/b1000f",g));
    check("  ends with a fold on the river, pot 1400 + 1000 uncalled",g.done&&!g.showdown&&g.street==3&&g.pot()==2400&&g.net()==vector<int>({-700,700}));
    check("  our history writes back the exact same string",g.history=="b300c/kb400c/kk/b1000f");

    check("ck/kk/b200c/kk replays to a showdown",good("ck/kk/b200c/kk",g)&&g.done&&g.showdown&&g.pot()==600);
    check("b20000c: all-in preflop, board runs out",good("b20000c",g)&&g.done&&g.showdown&&g.visible()==5);
    check("b300b900b2700c/b3000b17300c: 4-bet pot, flop all-in",good("b300b900b2700c/b3000b17300c",g)&&g.done&&g.showdown&&g.pot()==40000);
    check("partial hand b300c/k: not over, big blind checked, button to act",good("b300c/k",g)&&!g.done&&g.street==1&&g.to_act==0);

    cout<<"\nbad strings\n";
    bad("kk","button can't check facing the big blind");
    bad("b150","below the min raise");
    bad("b300ck","missing / after preflop");
    bad("b300/c","/ before the street is over");
    bad("b300c/kb400c/kk/b1000fk","action after the hand is over");
    bad("b300x","unknown character");
    bad("bc","b without an amount");
    bad("b30000","more than the stack");

    cout<<"\ncards and positions\n";
    check("card strings: Ac, Td, 2s",card_from_str("Ac")==12&&card_from_str("Td")==8+13&&card_from_str("2s")==39);
    check("bad card string gives -1",card_from_str("1x")==-1);
    g.button=0;
    g.new_hand();
    check("client_pos 1 = small blind = button seat, 0 = big blind",client_seat(g,1)==0&&client_seat(g,0)==1);
    check("incr strings: b400, c, k, f",incr('b',400)=="b400"&&incr('c',0)=="c"&&incr('k',0)=="k"&&incr('f',0)=="f");

    cout<<"\nround trip on random hands\n";
    mt19937 r(7);
    bool ok=true;
    int fails=0;
    for(int h=0;h<20000;h++){
        Game a(2,20000,50,100,h);
        a.new_hand();
        while(!a.done){
            Legal L=a.legal();
            vector<char> opts;
            if(L.can_fold) opts.push_back('f');
            if(L.can_check) opts.push_back('k');
            if(L.can_call){
                opts.push_back('c');
                opts.push_back('c');
            }
            if(L.can_raise) opts.push_back('b');
            char c=opts[r()%opts.size()];
            int to=0;
            if(c=='b') to=L.min_to+r()%(L.max_to-L.min_to+1);
            a.apply(c,to);
        }
        Game b(2,20000,50,100,h);
        b.new_hand();
        bool rok=replay(b,a.history);
        if(!rok||!b.done||b.pot()!=a.pot()||b.stack!=a.stack||b.history!=a.history||b.net()!=a.net()){
            ok=false;
            fails++;
        }
    }
    check("20000 random hands: play, write the string, replay it into a fresh game, same result ("+to_string(fails)+" mismatches)",ok);

    cout<<"\npassed "<<passed<<", failed "<<failed<<"\n";
    return 0;
}
