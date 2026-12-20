// Thresholds determined using ONLY each trace's end positions and end labels.
// Compilation: g++ -std=c++17 -O3 limits.cpp -o limits (assertions enabled).
#include "index.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <fstream>
#include <queue>
#include <tuple>
#include <functional>
#include <cstdint>
#include <set>
#include <random>
using namespace std;
struct Event {int64_t id,label,time;};
static_assert(sizeof(Event)==24);
struct End {int f,j,x,y;};
vector<End> endpoints(const vector<Event>& a){
    int m=0;for(const auto& v:a)m=max(m,int(v.id)+1);
    vector<int> start(m),finish(m);
    for(int i=1;i<=(int)a.size();i++){
        int u=a[i-1].id;if(!start[u])start[u]=i;finish[u]=i;
    }
    vector<End> z;
    for(int i=1;i<=(int)a.size();i++){
        int u=a[i-1].id;if(finish[u]!=i)continue;
        z.push_back({start[u],i,int(a[start[u]-1].label),int(a[i-1].label)});
    }
    return z;
}
struct Change{int f=0,x=0,y=0,h=0;};
struct Index{
    int n,s;vector<Change> c;
    Index(int n,const vector<End>& z):n(n),s(0),c(n+1){
        map<int,int> lab;
        for(auto e:z)for(int a:{e.x,e.y})if(!lab.count(a))lab[a]=s++;
        DynamicBasis basis(2*s,n);
        vector<int> left(s),right(s);
        int last=0;
        for(auto e:z){
            assert(e.j>last && e.j<=n && e.f>0 && e.f<=e.j);
            last=e.j;
            int x=lab[e.x],y=lab[e.y];
            int h=basis.insert(e.f,x+1,y+1+s);
            assert(h>=0&&h<=e.f);
            c[e.j]={e.f,left[x],right[y],h};
            left[x]=max(left[x],e.f);right[y]=max(right[y],e.f);
        }
    }
};
const int large=1000000000;
struct Value{int mn=large,mx=-large;};
Value mergeval(Value a,Value b){return {min(a.mn,b.mn),max(a.mx,b.mx)};}
struct Seg{
    vector<Value> tree;
    vector<int> lazy;
    int lo,hi;
    Seg(int L,const vector<char>& allowed):tree(4*allowed.size()+8),lazy(tree.size()),lo(L),hi(L+int(allowed.size())-1){
        build(1,lo,hi,allowed);
    }
    void build(int u,int a,int b,const vector<char>& avail){
        if(a==b){tree[u]={avail[a-lo]?0:large,0};return;}
        int m=(a+b)/2;build(2*u,a,m,avail);build(2*u+1,m+1,b,avail);
        tree[u]=mergeval(tree[2*u],tree[2*u+1]);
    }
    void shift(int u,int x){if(tree[u].mn!=large)tree[u].mn+=x;tree[u].mx+=x;lazy[u]+=x;}
    void push(int u){if(lazy[u]){shift(2*u,lazy[u]);shift(2*u+1,lazy[u]);lazy[u]=0;}}
    void inc(int u,int a,int b,int x,int y,int d){
        if(x<=a&&b<=y){shift(u,d);return;}
        push(u);int m=(a+b)/2;
        if(x<=m)inc(2*u,a,m,x,y,d);
        if(y>m)inc(2*u+1,m+1,b,x,y,d);
        tree[u]=mergeval(tree[2*u],tree[2*u+1]);
    }
    void add(int x,int y,int d){if(x<=y&&x<=hi&&y>=lo)inc(1,lo,hi,x,y,d);}
    Value query(int u,int a,int b,int x,int y){
        if(x<=a&&b<=y)return tree[u];
        push(u);int m=(a+b)/2;
        if(y<=m)return query(2*u,a,m,x,y);
        if(x>m)return query(2*u+1,m+1,b,x,y);
        return mergeval(query(2*u,a,m,x,y),query(2*u+1,m+1,b,x,y));
    }
};
// Returns {every admissible partition hits a block saving >=k,
//          some admissible partition hits a block saving >=k}.
pair<bool,bool> decide(const Index& z,int K,int l,int u,int k){
    const int n=z.n;assert(k>=1&&l>=1&&K*l<=n&&n<=K*u);
    vector<int> cut(n+1);
    priority_queue<int,vector<int>,greater<int>> top;
    for(int j=1;j<=n;j++){
        if(z.c[j].h>0){top.push(z.c[j].h);if(int(top.size())>k)top.pop();}
        if(int(top.size())==k)cut[j]=top.top();
    }
    if(!cut[n])return {false,false};
    int L=0,H=0;vector<char> prev(1,1);bool any=false;
    for(int r=1;r<=K;r++){
        int l2=max(r*l,n-(K-r)*u),u2=min(r*u,n-(K-r)*l);
        Seg seg(L,prev);vector<char> next(u2-l2+1);
        vector<int> sum(prev.size()+1);
        for(int i=L;i<=H;i++)sum[i-L+1]=sum[i-L]+prev[i-L];
        for(int j=L+1;j<=u2;j++){
            auto [f,x,y,h]=z.c[j];
            if(f){seg.add(h,f-1,-1);seg.add(x,f-1,1);seg.add(y,f-1,1);}
            if(j<l2)continue;
            int a=max(L,j-u),b=min(H,j-l);
            assert(a<=b);
            int m=min(b,cut[j]-1);
            bool ok=m<b&&sum[b-L+1]>sum[max(m+1,a)-L];
            if(a<=m){
                Value v=seg.query(1,L,H,a,m);assert(v.mx>=0&&v.mn>=0);
                any|=v.mx>=k;ok|=v.mn<k;
            }
            next[j-l2]=ok;
        }
        prev.swap(next);L=l2;H=u2;
    }
    assert(prev.size()==1);assert(any||prev[0]);
    return {!prev[0],any};
}
pair<int,int> range_of_peaks(const Index& z,int K,int l,int u){
    map<int,pair<bool,bool>> cache;
    auto ok=[&](int k,int mode){
        if(!cache.count(k))cache[k]=decide(z,K,l,u,k);
        return mode?cache[k].second:cache[k].first;
    };
    auto search=[&](int mode,int cap){
        int a=0,b=1;
        while(b<=cap&&ok(b,mode)){a=b;b=min(cap+1,b*2);}
        while(a+1<b){
            int k=(a+b)/2;
            if(ok(k,mode))a=k;
            else b=k;
        }
        return a;
    };
    int H=search(1,z.s);return {search(0,H),H};
}
#ifndef TEST_ONLY
int main(int argc,char**argv){
    assert(argc==3);ifstream in(argv[1],ios::binary|ios::ate);assert(in);
    size_t sz=in.tellg();assert(sz%sizeof(Event)==0&&sz>0);
    in.seekg(0);vector<Event> a(sz/sizeof(Event));in.read((char*)a.data(),sz);assert(in);
    int n=a.size();auto e=endpoints(a);a.clear();a.shrink_to_fit();
    Index z(n,e);
    for(int K:{8,10}){
        int l=90*n/(100*K),u=(110*n+100*K-1)/(100*K);
        auto [lo,hi]=range_of_peaks(z,K,l,u);
        cout<<argv[2]<<","<<n<<","<<e.size()<<","<<K<<","<<l<<","<<u<<","<<lo<<","<<hi<<"\n";
    }
}
#endif
