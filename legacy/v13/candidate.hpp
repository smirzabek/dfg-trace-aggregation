// The marked-index recurrence, with O(log(N+1)) work per (layer,end).
#define WINDOWS_AS_HEADER
#include "windows.cpp"
#include "index.hpp"
#include <map>
#include <array>
using Best=pair<ll,int>;
const ll INF=(1LL<<57);
const Best NIL={INF,-1};
struct Index {
    int n,m=0,s=0;
    vector<int> p,b,h,eta,f,alpha,beta;
    explicit Index(const vector<Event>& A):n(A.size()),p(n+1),b(n+1),h(n+1),eta(n+1),f(n+1),alpha(n+1),beta(n+1){
        for(auto e:A){m=max(m,1+(int)e.id);s=max(s,1+(int)e.a);}
        vector<int> first(m),last(m),seen(m),left(s),right(s);
        for(int j=1;j<=n;j++){
            int i=A[j-1].id;if(!first[i])first[i]=j;last[i]=j;
        }
        map<pair<int,int>,int> g;
        DynamicBasis forest(2*s,n);
#ifdef CHECK_BASIS
        vector<Edge> basis,tmp;
#endif
        for(int j=1;j<=n;j++){
            int i=A[j-1].id,z=A[j-1].a;
            int a=p[j]=seen[i];
            if(a){
                int& v=g[{A[a-1].a,z}];
                b[j]=min(a,v);v=max(a,v);
            }
            seen[i]=j;
            if(j==last[i]){
                int u=f[j]=first[i],x=A[u-1].a;
                alpha[j]=left[x]; beta[j]=right[z];
                left[x]=max(left[x],u);right[z]=max(right[z],u);
                h[j]=forest.insert(u,x+1,z+s+1);
#ifdef CHECK_BASIS
                Edge y{u,x,z+s};int ref=0;
                basis.insert(lower_bound(basis.begin(),basis.end(),y,earlier),y);
                DSU d(2*s);tmp.clear();
                for(Edge e:basis){
                    if(d.include(e.x,e.y))tmp.push_back(e);
                    else{assert(!ref);ref=e.f;}
                }
                basis.swap(tmp);
                assert(h[j]==ref);
#endif
            }
            eta[j]=max(eta[j-1],h[j]);
        }
    }
};
// all: best unrestricted predecessor, high: best unrestricted with T strictly
// above the node minimum, marked: best previous prefix with prior improvement.
struct Info{
    int mt;
    Best all, high, marked;
    void shift(ll price,int trees){
        mt+=trees;all.first+=price;
        if(high.second!=-1)high.first+=price;
        if(marked.first<INF/2)marked.first+=price;
    }
    Best positive()const{assert(mt>=0);return mt==0?high:all;}
};
Info join(const Info& a,const Info& b){
    int t=min(a.mt,b.mt);
    return {t,min(a.all,b.all),min(a.mt==t?a.high:a.all,b.mt==t?b.high:b.all),min(a.marked,b.marked)};
}
struct TTree{
    int L,H;
    vector<Info> node;
    vector<ll> cost;
    vector<int> dt;
    TTree(int l,const vector<ll>& a,const vector<ll>& b):L(l),H(l+int(a.size())-1),node(4*a.size()+4),cost(node.size()),dt(node.size()){
        build(1,L,H,a,b);
    }
    void build(int v,int x,int y,const vector<ll>&a,const vector<ll>&b){
        if(x==y){node[v]={0,{a[x-L],x},NIL,{b[x-L],x}};return;}
        int m=(x+y)/2;
        build(v*2,x,m,a,b);build(v*2+1,m+1,y,a,b);
        node[v]=join(node[2*v],node[2*v+1]);
    }
    void add(int v,int x,int y,int l,int r,ll price,int trees){
        if(l<=x&&y<=r){
            node[v].shift(price,trees);cost[v]+=price;dt[v]+=trees;return;
        }
        int m=(x+y)/2;
        if(l<=m)add(2*v,x,m,l,r,price,trees);
        if(r>m)add(2*v+1,m+1,y,l,r,price,trees);
        node[v]=join(node[2*v],node[2*v+1]);node[v].shift(cost[v],dt[v]);
    }
    void change(int l,int r,ll c,int z){
        if(l<=H&&r>=L&&l<=r)add(1,L,H,l,r,c,z);
    }
    Info query(int v,int x,int y,int l,int r){
        if(l<=x&&y<=r)return node[v];
        int m=(x+y)/2;
        Info q;
        if(r<=m)q=query(2*v,x,m,l,r);
        else if(l>m)q=query(2*v+1,m+1,y,l,r);
        else q=join(query(2*v,x,m,l,r),query(2*v+1,m+1,y,l,r));
        q.shift(cost[v],dt[v]);return q;
    }
};
struct Result{ll value;vector<int> cuts;};
array<Result,2> solve(const Index& d,int k,int lo,int hi,bool flags){
    int n=d.n;
    vector<int> low(k+1),high(k+1);
    vector<ll> prev{0},pri{INF};
    vector<vector<int>> par(k+1),pred(k+1);
    for(int r=1;r<=k;r++){
        int L=low[r-1],H=high[r-1],l=low[r]=max(r*lo,n-(k-r)*hi),u=high[r]=min(r*hi,n-(k-r)*lo);
        TTree tree(L,prev,pri);
        int ct=u-l+1;
        vector<ll> na(ct),ny(ct);
        par[r].resize(ct);pred[r].resize(ct);
        for(int j=L+1;j<=u;j++){
            tree.change(d.b[j],j-1,128,0);
            if(flags)tree.change(d.p[j],j-1,1,0);
            if(d.f[j]){
                tree.change(0,d.h[j]-1,-128,1);
                tree.change(0,d.f[j]-1,0,-1);
                tree.change(d.alpha[j],d.f[j]-1,0,1);
                tree.change(d.beta[j],d.f[j]-1,0,1);
            }
            if(j<l)continue;
            int a=max(L,j-hi),z=min(H,j-lo);assert(a<=z);
            auto block=tree.query(1,L,H,a,z);
            Best u0=block.all,u1=block.marked;
            int index=u1.second;
            int stop=min(z,d.eta[j]-1);
            if(a<=stop){
                auto use=stop==z?block:tree.query(1,L,H,a,stop);
                auto temp=use.positive();
                if(temp<u1){u1=temp;index=-1-temp.second;}
            }
            na[j-l]=8*((u0.first+7)/8);
            ny[j-l]=u1.first>=INF/2?INF:8*((u1.first+7)/8);
            par[r][j-l]=u0.second;pred[r][j-l]=index;
        }
        prev.swap(na);pri.swap(ny);
    }
    array<Result,2> ans;
    for(int req=0;req<2;req++){
        ll v=(req?pri:prev)[0];
        if(v>=INF/2){ans[req].value=-1;continue;}
        int y=req;
        vector<int> cuts(k+1);cuts[k]=n;
        for(int r=k;r>=1;r--){
            int t=(y?pred:par)[r][cuts[r]-low[r]];
            if(t<0){y=0;t=-t-1;}
            cuts[r-1]=t;
        }
        assert(!y&&!cuts.front());
        ans[req]={v/8+16*k,move(cuts)};
    }
    return ans;
}
