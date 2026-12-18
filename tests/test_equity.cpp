#include "../apps/equity.hpp"
#include <chrono>
#include <iomanip>

void show_eq(string a,string b,string board){
    auto t0=chrono::steady_clock::now();
    vector<double> e=equity(hand(a),hand(b),hand(board));
    double sec=chrono::duration<double>(chrono::steady_clock::now()-t0).count();
    string bs="";
    if(board!="") bs="  board "+board;
    cout<<"  "<<a<<" vs "<<b<<bs<<"\n";
    cout<<"     win "<<setw(6)<<100*e[0]<<"%   tie "<<setw(5)<<100*e[1]<<"%   lose "<<setw(6)<<100*e[2]<<"%   boards "<<(long long)e[3]<<"   "<<sec<<"s\n";
}

int main(){
    cout<<fixed<<setprecision(2);
    cout<<"preflop\n";
    show_eq("AsAh","KdKc","");
    show_eq("AsKs","QdQc","");
    show_eq("AsKd","QhQc","");
    show_eq("7c2d","AsAh","");
    show_eq("AsKd","AhKc","");
    cout<<"\nwith a board\n";
    show_eq("AsAh","KdKc","Kh7c2s");
    show_eq("AsKs","QdQc","Js9s3d");
    show_eq("AsAh","KdKc","Kh7c2sKs");
    return 0;
}
