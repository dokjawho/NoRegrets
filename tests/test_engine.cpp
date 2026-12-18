#include "../apps/engine.hpp"

int passed=0,failed=0;

void check(string name,bool ok){
    if(ok) passed++;
    else failed++;
    string res="FAIL";
    if(ok) res="ok  ";
    cout<<"  "<<res<<"  "<<name<<"\n";
}

vector<int> cards(string s){
    vector<int> v;
    for(int i=0;i+1<(int)s.size();i+=2){
        int r=RANKS.find(s[i]);
        int su=SUITS.find(s[i+1]);
        v.push_back(su*13+r);
    }
    return v;
}

void set_cards(Game &g,vector<string> holes,string board){
    for(int p=0;p<g.n;p++) g.hole[p]=cards(holes[p]);
    g.board=cards(board);
}

string nets(Game &g){
    vector<int> r=g.net();
    string s="";
    for(int x:r) s+=to_string(x)+" ";
    return s;
}

int main(){
    cout<<"heads-up blinds\n";
    Game g(2,20000,50,100,1);
    g.new_hand();
    cout<<g.show();
    check("button posts small blind 50",g.street_in[0]==50&&g.stack[0]==19950);
    check("other seat posts big blind 100",g.street_in[1]==100&&g.stack[1]==19900);
    check("button acts first preflop",g.to_act==0);
    Legal L=g.legal();
    check("button can fold, call 50, raise to 200..20000",L.can_fold&&L.can_call&&L.call_amt==50&&!L.can_check&&L.can_raise&&L.min_to==200&&L.max_to==20000);

    vector<int> all;
    for(int p=0;p<2;p++) for(int c:g.hole[p]) all.push_back(c);
    for(int c:g.board) all.push_back(c);
    sort(all.begin(),all.end());
    check("9 dealt cards all different",unique(all.begin(),all.end())==all.end());

    g.apply('c');
    L=g.legal();
    check("button limps, big blind gets the option: check or raise",g.to_act==1&&L.can_check&&!L.can_fold&&L.can_raise&&L.min_to==200);

    cout<<"\na full hand to showdown\n";
    g.apply('k');
    check("limp + check ends preflop, flop has 3 cards",g.street==1&&g.visible()==3&&g.pot()==200);
    check("after the flop the big blind acts first",g.to_act==1);
    L=g.legal();
    check("flop: bet starts at 0, min bet is one big blind",g.bet==0&&L.can_check&&L.min_to==100);
    g.apply('k');
    g.apply('k');
    check("check check goes to the turn",g.street==2&&g.visible()==4);
    g.apply('b',200);
    L=g.legal();
    check("bet 200 on the turn, min raise is to 400",g.to_act==0&&L.call_amt==200&&L.min_to==400);
    g.apply('c');
    check("call goes to the river",g.street==3&&g.visible()==5&&g.pot()==600);
    g.apply('k');
    g.apply('k');
    cout<<g.show();
    check("check check on the river is a showdown",g.done&&g.showdown);
    check("history in slumbot format: ck/kk/b200c/kk",g.history=="ck/kk/b200c/kk");

    cout<<"\nfolds and illegal actions\n";
    g.new_hand();
    check("check while facing the big blind is rejected",!g.apply('k'));
    check("raise to 150 (below min 200) is rejected",!g.apply('b',150));
    check("raise to 20001 (more than the stack) is rejected",!g.apply('b',20001));
    check("rejected actions changed nothing",g.to_act==0&&g.pot()==150&&g.history=="");
    g.apply('b',300);
    g.apply('f');
    check("raise then fold ends the hand, no showdown",g.done&&!g.showdown&&g.history=="b300f");
    check("no actions after the hand is over",!g.apply('k'));

    cout<<"\nmin raise\n";
    g.new_hand();
    g.apply('b',300);
    L=g.legal();
    check("button raises to 300, big blind calls 200 or raises to at least 500",g.to_act==1&&L.call_amt==200&&L.min_to==500&&L.max_to==20000);
    g.apply('b',900);
    L=g.legal();
    check("big blind 3-bets to 900, button min raise is 1500",g.to_act==0&&L.call_amt==600&&L.min_to==1500);

    cout<<"\nall-ins\n";
    g.new_hand();
    g.apply('b',20000);
    g.apply('c');
    check("all-in and call preflop deals the whole board straight to showdown",g.done&&g.showdown&&g.street==3&&g.visible()==5&&g.pot()==40000);
    check("history has no empty streets: b20000c",g.history=="b20000c");

    Game s(2,20000,50,100,2);
    s.starts[1]=250;
    s.new_hand();
    s.apply('b',300);
    L=s.legal();
    check("big blind with 150 left facing 300: call is all-in for 150, no raise",L.call_amt==150&&!L.can_raise&&L.max_to==250);
    s.apply('c');
    check("short call all-in runs the board out",s.done&&s.showdown&&s.pot()==550);

    Game s2(2,20000,50,100,3);
    s2.starts[1]=400;
    s2.new_hand();
    s2.apply('b',300);
    L=s2.legal();
    check("big blind with 400 total facing 300: can only raise all-in to 400",L.can_raise&&L.min_to==400&&L.max_to==400);
    s2.apply('b',400);
    L=s2.legal();
    check("short all-in raise does not reopen: button can only call or fold",s2.to_act==0&&L.can_call&&L.call_amt==100&&!L.can_raise);

    cout<<"\n3-handed\n";
    Game t(3,20000,50,100,4);
    t.new_hand();
    cout<<t.show();
    check("seat after button posts small blind",t.street_in[1]==50);
    check("next seat posts big blind",t.street_in[2]==100);
    check("button acts first preflop (seat after big blind)",t.to_act==0);
    L=t.legal();
    check("button can call 100 or raise to 200..20000",L.call_amt==100&&L.min_to==200&&L.max_to==20000);
    t.apply('b',300);
    t.apply('f');
    t.apply('c');
    check("raise, small blind folds, big blind calls: flop",t.street==1&&t.pot()==650);
    check("small blind folded so the big blind acts first on the flop",t.to_act==2);
    t.apply('k');
    t.apply('b',200);
    t.apply('b',600);
    L=t.legal();
    check("check, bet 200, raise to 600: big blind can call 400 or raise to 1000",t.to_act==0&&L.call_amt==400&&L.min_to==1000);

    Game u(3,20000,50,100,5);
    u.starts[0]=1000;
    u.new_hand();
    u.apply('b',1000);
    u.apply('c');
    u.apply('f');
    check("short button all-in, one caller, one fold: board runs out",u.done&&u.showdown&&u.pot()==2100);

    t.button=1;
    t.new_hand();
    check("button moves: blinds and first actor move with it",t.street_in[2]==50&&t.street_in[0]==100&&t.to_act==1);

    cout<<"\npayouts\n";
    g.new_hand();
    g.apply('b',300);
    g.apply('f');
    check("raise and fold: button +100, big blind -100   ["+nets(g)+"]",g.net()==vector<int>({100,-100}));

    g.new_hand();
    set_cards(g,{"AsAh","KdKc"},"2c7d9hJs3c");
    g.apply('b',300);
    g.apply('c');
    g.apply('b',500);
    g.apply('c');
    g.apply('k');
    g.apply('k');
    g.apply('k');
    g.apply('k');
    check("aces beat kings at showdown: +800 / -800   ["+nets(g)+"]",g.showdown&&g.net()==vector<int>({800,-800}));

    g.new_hand();
    set_cards(g,{"2c3d","4h5c"},"AsKsQdJcTh");
    g.apply('b',20000);
    g.apply('c');
    check("board plays for both: split, 0 / 0   ["+nets(g)+"]",g.net()==vector<int>({0,0}));

    Game sh(2,20000,50,100,6);
    sh.starts[1]=250;
    sh.new_hand();
    set_cards(sh,{"7c2d","AsAh"},"KdQc9h4s3c");
    sh.apply('b',300);
    sh.apply('c');
    check("uncalled 50 goes back: short big blind wins only 250   ["+nets(sh)+"]",sh.net()==vector<int>({-250,250}));
    sh.new_hand();
    set_cards(sh,{"AsAh","7c2d"},"KdQc9h4s3c");
    sh.apply('b',300);
    sh.apply('c');
    check("button wins: gets its uncalled 50 back plus 250   ["+nets(sh)+"]",sh.net()==vector<int>({250,-250}));

    Game sp(3,20000,50,100,7);
    sp.starts={1000,5000,20000};
    sp.new_hand();
    set_cards(sp,{"AsAh","KsKh","QsQh"},"2c7d9hJc3d");
    sp.apply('b',1000);
    sp.apply('b',5000);
    sp.apply('c');
    check("side pots: shortest wins main 3000, middle wins side 8000   ["+nets(sp)+"]",sp.net()==vector<int>({2000,3000,-5000}));
    sp.new_hand();
    set_cards(sp,{"QsQh","KsKh","AsAh"},"2c7d9hJc3d");
    sp.apply('b',1000);
    sp.apply('b',5000);
    sp.apply('c');
    check("side pots: biggest stack has the best hand and takes all   ["+nets(sp)+"]",sp.net()==vector<int>({-1000,-5000,6000}));

    Game fo(3,20000,50,100,8);
    fo.new_hand();
    set_cards(fo,{"7c2d","AsAh","8c3d"},"KdQc9h4s5c");
    fo.apply('b',300);
    fo.apply('f');
    fo.apply('c');
    fo.apply('k');
    fo.apply('k');
    fo.apply('k');
    fo.apply('k');
    fo.apply('k');
    fo.apply('k');
    check("folded aces win nothing, their 50 goes to the winner   ["+nets(fo)+"]",fo.net()==vector<int>({-300,-50,350}));

    Game od(3,20000,25,100,9);
    od.new_hand();
    set_cards(od,{"2c3d","7h8h","4h5c"},"AsKsQdJcTh");
    od.apply('b',300);
    od.apply('f');
    od.apply('c');
    od.apply('k');
    od.apply('k');
    od.apply('k');
    od.apply('k');
    od.apply('k');
    od.apply('k');
    check("split with odd chip: 625 pot, first winner after button gets 313   ["+nets(od)+"]",od.payout()==vector<int>({312,0,313}));

    cout<<"\nrandom hands\n";
    mt19937 r(123);
    bool ok=true;
    long long hands=0;
    for(int players=2;players<=6;players++){
        Game rg(players,20000,50,100,players);
        for(int h=0;h<20000;h++){
            for(int i=0;i<players;i++) rg.starts[i]=100+r()%30000;
            rg.button=h%players;
            rg.new_hand();
            int steps=0;
            while(!rg.done&&steps<1000){
                Legal L=rg.legal();
                vector<char> opts;
                if(L.can_fold) opts.push_back('f');
                if(L.can_check) opts.push_back('k');
                if(L.can_call){
                    opts.push_back('c');
                    opts.push_back('c');
                }
                if(L.can_raise) opts.push_back('b');
                char a=opts[r()%opts.size()];
                int to=0;
                if(a=='b') to=L.min_to+r()%(L.max_to-L.min_to+1);
                if(!rg.apply(a,to)) ok=false;
                steps++;
            }
            if(!rg.done) ok=false;
            vector<int> won=rg.payout();
            int tw=0,tn=0;
            for(int i=0;i<players;i++){
                tw+=won[i];
                tn+=won[i]-rg.hand_in[i];
                if(rg.stack[i]<0||rg.hand_in[i]>rg.starts[i]) ok=false;
            }
            if(tw!=rg.pot()||tn!=0) ok=false;
            hands++;
        }
    }
    check("100000 random hands, 2 to 6 players: every hand ends, payouts add up to the pot, nobody wins or loses chips from nowhere",ok);

    cout<<"\npassed "<<passed<<", failed "<<failed<<"\n";
    return 0;
}
