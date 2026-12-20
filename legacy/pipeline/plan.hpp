// Same class of feasible blocks for all methods. Reuse the endpoint index.
// Three DP sweeps per layer for E: one for P, two for W=min(U,G).
using IX=edgeonly::Index;
namespace dp {
using ll=long long;
using Best=pair<ll,int>;
const ll INF=1LL<<55;
#include "../v13/range.hpp"
}
vector<int> increments(const V& a,size_t m){
    vector<int> last(m),b(a.size()+1);
    map<pair<int,int>,int> lastedge;
    for(int j=1;j<=int(a.size());j++){
        auto r=a[j-1];int p=last[r.id];
        if(p){
            auto& z=lastedge[{a[p-1].label,r.label}];
            b[j]=min(p,z);z=max(p,z);
        }
        last[r.id]=j;
    }
    return b;
}
struct Plan {long long bytes;vector<int> cut;};
Plan optimize(const IX& z,const vector<int>& inc,int K,int lo,int hi,bool partial){
    int n=z.n;
    vector<int>L{0},H{0};
    vector<vector<int>> pred(K+1);
    vector<long long> prev{0};
    for(int r=1;r<=K;r++){
        int l=L.back(),u=H.back(),p=max(r*lo,n-(K-r)*hi),q=min(r*hi,n-(K-r)*lo);
        vector<long long> now(q-p+1,dp::INF);
        if(partial)pred[r].resize(now.size());
        for(int mode=partial?2:0;mode<=(partial?2:1);++mode){
            dp::Tree t(l,prev);
            for(int j=l+1;j<=q;j++){
                t.plusrange(inc[j],j-1,1);
                auto [f,x,y,h]=z.c[j];
                if(mode==1&&f){
                    t.plusrange(0,f-1,-1);t.plusrange(x,f-1,1);t.plusrange(y,f-1,1);
                }
                if(mode==2&&h)t.plusrange(0,h-1,-1);
                if(j<p)continue;
                auto [c,v]=t.ask(1,l,u,max(l,j-hi),min(u,j-lo));
                if(c<now[j-p]){
                    now[j-p]=c;
                    if(partial)pred[r][j-p]=v;
                }
            }
        }
        prev.swap(now);L.push_back(p);H.push_back(q);
    }
    vector<int> cuts;
    if(partial){
        cuts.resize(K+1);cuts[K]=n;
        for(int j=K;j>0;--j)cuts[j-1]=pred[j][cuts[j]-L[j]];
        assert(!cuts.front());
        for(int j=1;j<=K;j++)assert(cuts[j]-cuts[j-1]>=lo&&cuts[j]-cuts[j-1]<=hi);
    }
    return {16*(prev[0]+K),move(cuts)};
}
// For the local-exact ablation every feasible previous cut starts as reachable
// in each layer. At h=0 a profitable block requires xi>=1 and tau>=1.
pair<int,int> independent(const IX& z,int K,int lo,int hi){
    int n=z.n,L=0,H=0,must=0,can=0;
    vector<int> cut(n+1);
    for(int j=1;j<=n;j++)cut[j]=max(cut[j-1],z.c[j].h);
    for(int r=1;r<=K;r++){
        int p=max(r*lo,n-(K-r)*hi),q=min(r*hi,n-(K-r)*lo);
        edgeonly::Seg seg(L,vector<char>(H-L+1,1));bool all=true;
        for(int j=L+1;j<=q;j++){
            auto [f,x,y,h]=z.c[j];
            if(f){seg.add(h,f-1,-1);seg.add(x,f-1,1);seg.add(y,f-1,1);}
            if(j<p)continue;
            int a=max(L,j-hi),b=min(H,j-lo),m=min(b,cut[j]-1);
            assert(a<=b);
            if(m<b)all=false;
            if(a<=m){
                auto v=seg.query(1,L,H,a,m);
                if(v.mn<1)all=false;
                if(v.mx>=1)can|=1<<(r-1);
            }
        }
        if(all)must|=1<<(r-1);
        L=p;H=q;
    }
    return {must,can};
}
