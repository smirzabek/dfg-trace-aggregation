#include <bits/stdc++.h>
#include "../v13/index.hpp"
#ifdef NDEBUG
#error This experiment requires assertions.
#endif
using namespace std;
namespace edgeonly{
#define TEST_ONLY
#include "../v13/limits.cpp"
}
#include "io.hpp"
#include "plan.hpp"
#include "wire.hpp"
using Clock=chrono::steady_clock;
using Dur=long long;
Dur elapsed(Clock::time_point a,Clock::time_point b){return chrono::duration_cast<chrono::nanoseconds>(b-a).count();}
Counts oracle(string csv){
    ifstream in(csv);assert(in);string s;getline(in,s);Counts f;
    while(getline(in,s)){
        replace(s.begin(),s.end(),',',' ');istringstream row(s);
        char c;int a,b;U v;row>>c>>a>>b>>v;assert(row);
        f[c=='F'?key(a,b):c=='S'?key(START,a):key(a,END)]+=v;
    }
    return f;
}
int main(int argc,char**argv){
    // prepare: XES, raw binary, expected CASE and TIME digests
    assert(argc>1);string task=argv[1];
    if(task=="prepare"){
        assert(argc==6);auto a=Reader().read(argv[2]);
        {ofstream f(argv[3],ios::binary);f.write((char*)a.data(),24*a.size());assert(f);}
        order_rows(a,false);assert(digest(a)==argv[4]);order_rows(a,true);assert(digest(a)==argv[5]);return 0;
    }
    // table or xes: file,name,rounds,SQL,case/time digest
    assert(argc==7);string path=argv[2],name=argv[3];int rounds=stoi(argv[4]);
    bool time_order=name.find("_TIME")!=string::npos;
    auto ref=oracle(argv[5]);int shift=accumulate(name.begin(),name.end(),0);
    assert(task=="table"||task=="xes");
    for(int K:{8,10}){
        const vector<string> sched=(task=="table")?vector<string>{"EHFP","HPEF","PFHE","FEPH"}:vector<string>{"EH","HE"};
        vector<int> canon;
        for(int t=0;t<=rounds;t++){
            string seq=sched[(shift+K+t)%sched.size()];
            for(char method:seq){
                auto t0=Clock::now();
                V a=task=="table"?binary(path):Reader().read(path);
                auto t1=Clock::now();
                int n=a.size();assert(n>0&&n<=1800000);
                auto sizes=order_rows(a,time_order);
                auto t2=Clock::now();
                int lo=9*n/(10*K),hi=(11*n+10*K-1)/(10*K);
                int sign=-2,mask=-1,may=-1,scr=-2;
                Plan p{-1,{}};Dur screen_ns=0,w_ns=0;
                if(method=='F'){
                    for(int j=0;j<=K;j++)p.cut.push_back(j*n/K);
                }else{
                    IX z(n,edgeonly::endpoints(a));
                    if(method=='H'){
                        auto s0=Clock::now();
                        auto ans=edgeonly::decide(z,K,lo,hi,1);
                        scr=sign=ans.first?1:ans.second?-1:0;screen_ns=elapsed(s0,Clock::now());
                    }
                    auto inc=increments(a,sizes.size());
                    p=optimize(z,inc,K,lo,hi,true);
                    if(method=='E'||(method=='H'&&sign==-1)){
                        auto w0=Clock::now();
                        auto w=optimize(z,inc,K,lo,hi,false);
                        sign=w.bytes>p.bytes;assert(w.bytes>=p.bytes);w_ns=elapsed(w0,Clock::now());
                    }
                }
                auto t3=Clock::now();
                auto packets=execute(a,sizes,p.cut);
                auto t4=Clock::now();
                auto out=reconstruct(packets);
                auto t5=Clock::now();
                assert(out.counts==ref);
                if(method!='F'){
                    assert(p.bytes==out.reply);
                    if(canon.empty())canon=p.cut;
                    assert(canon==p.cut);
                }
                if(!t){
                    assert(digest(a)==argv[6]);
                    if(task=="table"&&method=='H'){
                        tie(mask,may)=independent(IX(n,edgeonly::endpoints(a)),K,lo,hi);
                        cerr<<name<<","<<K<<","<<mask<<","<<may<<","<<scr<<"\n";
                    }
                    continue;
                }
                cout<<task<<","<<name<<","<<K<<","<<t<<","<<seq<<","<<method<<","<<scr<<","<<sign<<","<<out.reply<<","<<16LL*n+8*K<<","<<elapsed(t0,t1)<<","<<elapsed(t1,t2)<<","<<elapsed(t2,t3)<<","<<screen_ns<<","<<w_ns<<","<<elapsed(t3,t4)<<","<<elapsed(t4,t5)<<","<<elapsed(t0,t5)<<",1,";
                for(int j=0;j<=K;j++)cout<<(j?" ":"")<<p.cut[j];
                cout<<"\n";
            }
        }
    }
}
