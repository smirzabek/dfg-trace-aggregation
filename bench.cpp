// H0, h=0. Compare two procedures returning the same yes/no decision.
// We time a single CPU thread on a prepared input, without a disk read.
// The optional instrumented build measures requested dynamic payload, not RSS.
#include <bits/stdc++.h>
#include "v13/index.hpp"
using namespace std;
#ifdef HEAP_PROBE
static size_t live_bytes=0,peak=0;
void* operator new(size_t n){
    auto p=static_cast<max_align_t*>(std::malloc(sizeof(max_align_t)+max(size_t(1),n)));
    if(!p)throw std::bad_alloc();
    memcpy(p,&n,sizeof(n));live_bytes+=n;peak=max(peak,live_bytes);return p+1;
}
void operator delete(void* pv) noexcept{
    if(pv){auto p=static_cast<max_align_t*>(pv)-1;size_t n;memcpy(&n,p,sizeof(n));assert(live_bytes>=n);live_bytes-=n;free(p);}
}
void operator delete(void* p,size_t) noexcept{::operator delete(p);}
void* operator new[](size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept{::operator delete(p);}
void operator delete[](void* p,size_t) noexcept{::operator delete(p);}
#endif

namespace edgeonly {
#define TEST_ONLY
#include "v13/limits.cpp"
}
namespace pricing {
#include "v13/candidate.hpp"
#include "v13/range.hpp"
// Minima of W and P. No parents, alignment bits, traceback or q profile.
// When h=0, P can replace W in every block.
pair<ll,ll> solve_both(const Index& z,int K,int l,int u) {
    int n=z.n,L=0,H=0;
    vector<ll> W{0},P{0};
    for(int r=1;r<=K;r++){
        int a=max(r*l,n-(K-r)*u),b=min(r*u,n-(K-r)*l);
        vector<ll> w(b-a+1,INF),p(b-a+1,INF);
        for(int mode=0;mode<3;++mode){
            Tree t(L,mode==2?P:W);
            auto &dest=mode==2?p:w;
            for(int j=L+1;j<=b;++j){
                t.plusrange(z.b[j],j-1,1);
                if(mode==1 && z.f[j]){
                    t.plusrange(0,z.f[j]-1,-1);
                    t.plusrange(z.alpha[j],z.f[j]-1,1);
                    t.plusrange(z.beta[j],z.f[j]-1,1);
                }
                if(mode==2 && z.h[j])t.plusrange(0,z.h[j]-1,-1);
                if(j<a)continue;
                int x=max(L,j-u),y=min(H,j-l);
                dest[j-a]=min(dest[j-a],t.ask(1,L,H,x,y).first);
            }
        }
        L=a;H=b;W.swap(w);P.swap(p);
    }
    return {16*(W.at(0)+K),16*(P.at(0)+K)};
}
}
template<class Event> vector<Event> read_events(const string& f){
    ifstream in(f,ios::binary|ios::ate);assert(in);long long sz=in.tellg();assert(sz>0&&sz%24==0);
    vector<Event> all(sz/24);in.seekg(0);in.read((char*)all.data(),sz);assert(in);return all;
}
// Both C++ components use identical 24-byte input layout but distinct names.
// Build once outside of the timed region. Each method reads just one layout.
int main(int argc,char**argv){
    assert(argc==4);
    auto full=read_events<pricing::Event>(argv[1]);
    auto raw=read_events<edgeonly::Event>(argv[1]);
    int n=full.size(),rounds=stoi(argv[3]);
    string name(argv[2]);
    assert(n<=1800000);
    for(int K:{8,10}){
        int l=9*n/(10*K),u=(11*n+10*K-1)/(10*K);
        auto exact=[&](){return pricing::solve_both(pricing::Index(full),K,l,u);};
        auto screen=[&](){
            auto ends=edgeonly::endpoints(raw);
            auto a=edgeonly::decide(edgeonly::Index(n,ends),K,l,u,1);
            return a.first?1:(a.second?-1:0);
        };
        pair<long long,long long> prices;int sign=0;
        for(int t=0;t<=rounds;t++){
            // Each method visits each order position twice in every 6 rounds.
            const char* orders[]={"ESH","HSE","SHE","EHS","HES","SEH"};
            int off=0;for(unsigned char c:name)off+=int(c);
            string order=orders[(off+t+K)%6];
            for(char method:order){
                int answer=0;pair<long long,long long> result{};
                long long bytes=0,elapsed=0;
#ifdef HEAP_PROBE
                size_t base=live_bytes;peak=base;
#else
                auto t0=chrono::steady_clock::now();
#endif
                if(method=='E'){result=exact();answer=result.first>result.second;}
                else {
                    answer=screen();
                    if(method=='H' && answer==-1){result=exact();answer=result.first>result.second;}
                }
#ifdef HEAP_PROBE
                assert(base==live_bytes);bytes=peak-base;
#else
                auto t1=chrono::steady_clock::now();
                elapsed=chrono::duration_cast<chrono::nanoseconds>(t1-t0).count();
#endif
                if(t==0){if(method=='E')prices=result;if(method=='S')sign=answer;}
                else {
                    assert(method=='S'?answer==sign:answer==(prices.first>prices.second));
                    if(result.first)assert(result==prices);
                    cout<<name<<","<<K<<","<<t<<","<<order<<","<<method<<","<<answer<<","<<prices.first<<","<<prices.second<<","<<elapsed<<","<<bytes<<"\n";
                }
            }
        }
    }
}

