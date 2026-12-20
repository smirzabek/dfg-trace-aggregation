// Every block (t,j] of an ordered event log. 1-based row numbers.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>
using namespace std;
using ll=long long;
struct Event {int64_t id,a,time;};
static_assert(sizeof(Event)==24);
struct Edge {int f,x,y;};
bool earlier(Edge a,Edge b){return a.f>b.f;}
struct DSU {
    vector<int> p;
    vector<char> cyclic;
    explicit DSU(int n):p(n,-1),cyclic(n,0){}
    int root(int a){while(p[a]>=0)a=p[a];return a;}
    bool include(int a,int b){
        a=root(a); b=root(b);
        if(a==b){if(cyclic[a])return false;cyclic[a]=1;return true;}
        if(cyclic[a] && cyclic[b])return false;
        if(p[a]>p[b])swap(a,b);
        p[a]+=p[b];p[b]=a;cyclic[a]|=cyclic[b];return true;
    }
};
ll tri(ll a){return a<=0?0:a*(a+1)/2;}
// Number of pairs of integer coordinates in [a,b] x [p,q] with j-t<=d.
ll atmost(int a,int b,int p,int q,int d){
    if(a>b||p>q)return 0;
    ll v=d+b-p+1, w=b-a+1, h=q-p+1;
    return tri(v)-tri(v-w)-tri(v-h)+tri(v-w-h);
}
ll slab(int a,int b,int p,int q,int l,int u){
    if(a>b||p>q||l>u||q-a<l||p-b>u)return 0;
    if(q-a<=u&&p-b>=l)return 1LL*(q-p+1)*(b-a+1);
    return atmost(a,b,p,q,u)-atmost(a,b,p,q,l-1);
}
struct Witness{
    int len=0,t=-1,j=-1;
    void update(int a,int q,int lo,int hi,int p,int b){
        int w=min(q-a,hi);
        if(w>=lo&&w>len){
            int x=max(a,p-w);assert(x<=b && x+w<=q);
            len=w;t=x;j=x+w;
        }
    }
};
struct Counts{
    ll count=0,smallerU=0,equal=0,betterP=0,sumDelta=0;
    int peak=0;
    Witness wU,wUG,wP,wPeak;
    void add(int a,int b,int p,int q,int l,int u,int c,int v,int rho){
        ll m=slab(a,b,p,q,l,u);
        if(!m)return;
        assert(m>0);
        int delta=min(c,v)-rho;
        assert(0<=rho&&rho<=c&&rho<=v&&delta>=0);
        count+=m;
        if(c<v){smallerU+=m;wU.update(a,q,l,u,p,b);}
        if(c==v)equal+=m;
        if(c<=v)wUG.update(a,q,l,u,p,b);
        if(delta>0){
            betterP+=m;sumDelta+=m*delta;
            wP.update(a,q,l,u,p,b);
            if(delta>peak){peak=delta;wPeak=Witness();}
            if(delta==peak)wPeak.update(a,q,l,u,p,b);
        }
    }
};
struct Band{
    int n,k,l,u;
    Counts all,usable;
    Band(int n0,int k0,int lo,int hi):n(n0),k(k0),l(lo),u(hi){}
    void add(int a,int b,int p,int q,int c,int v,int rho){
        if(q-a<l||p-b>u||p>q||a>b)return;
        all.add(a,b,p,q,l,u,c,v,rho);
        if(!k)return;
        // An interval is counted once per feasible layer. A repeated interval is not a new sample.
        int first=max({1,1+(a+u-1)/u,k-(n-p)/l});
        int last=min({k,1+b/l,k-(n-q+u-1)/u});
        for(int r=first;r<=last;r++){
            int x=max(a,(r-1)*l),y=min(b,(r-1)*u);
            int zz=max(p,n-(k-r)*u),w=min(q,n-(k-r)*l);
            usable.add(x,y,zz,w,l,u,c,v,rho);
        }
    }
    void validate(){
        assert(all.count==slab(0,n-1,1,n,l,u));
        if(k){
            ll cnt=0;
            for(int r=1;r<=k;r++)
                cnt+=slab((r-1)*l,(r-1)*u,n-(k-r)*u,n-(k-r)*l,l,u);
            assert(cnt==usable.count);
        }
    }
};
struct Analyse{
    int n,sigma,ncase,sl,sr;
    vector<Band> bands;
    Analyse(const vector<Event>& A, bool real):n(A.size()),sigma(0),ncase(0){
        for(auto e:A){
            assert(e.id>=0&&e.id<n&&e.a>=0&&e.a<1000000);
            sigma=max(sigma,(int)e.a+1);
            ncase=max(ncase,(int)e.id+1);
        }
        vector<int> f(ncase),z(ncase);
        for(int j=1;j<=n;j++){
            int i=A[j-1].id;
            if(!f[i])f[i]=j;
            z[i]=j;
        }
        vector<char> S(sigma),T(sigma);
        vector<int> d;
        for(int j=1;j<=n;j++){
            int i=A[j-1].id;
            if(z[i]==j){
                S[A[f[i]-1].a]=1;T[A[j-1].a]=1;
                d.push_back(j);
            }
        }
        sl=accumulate(S.begin(),S.end(),0);
        sr=accumulate(T.begin(),T.end(),0);
        ncase=d.size();
        int cap=sl+sr+1;
        bands.emplace_back(n,0,1,n);
        if(real){
            for(int k:{8,10,32,128,512})
                bands.emplace_back(n,k,(90*n)/(100*k),(110*n+100*k-1)/(100*k));
        }else{
            for(int k=1;k<=n;k++)for(int l=1;l*k<=n;l++)for(int u=l;u<=n;u++)
                if(k*u>=n)bands.emplace_back(n,k,l,u);
        }
        vector<Edge> basis,tmp;vector<int> top;
        vector<unsigned char> hit(2*sigma);
        for(auto& b:bands)b.add(0,n-1,1,d[0]-1,0,0,0);
        for(int jj=0;jj<ncase;jj++){
            int j=d[jj],r=(jj+1<ncase?d[jj+1]-1:n);
            int i=A[j-1].id,start=f[i];
            Edge e{start,(int)A[start-1].a,sigma+(int)A[j-1].a};
            basis.insert(lower_bound(basis.begin(),basis.end(),e,earlier),e);
            DSU ds(2*sigma);tmp.clear();
            for(auto arc:basis)if(ds.include(arc.x,arc.y))tmp.push_back(arc);
            assert(tmp.size()+1>=basis.size());
            basis.swap(tmp);
            top.insert(lower_bound(top.begin(),top.end(),start,greater<int>()),start);
            if((int)top.size()>cap)top.pop_back();
            // As t decreases, retained thresholds activate one by one.
            // Every vertex seen in a rejected edge was already covered.
            int c=0,v=0,rho=0,hi=n-1;
            fill(hit.begin(),hit.end(),0);
            while(true){
                int ct=c<(int)top.size()?top[c]:0;
                int rt=rho<(int)basis.size()?basis[rho].f:0;
                int t=max(ct,rt);
                if(t<=hi){
                    for(auto& b:bands)b.add(t,hi,j,r,c,v,rho);
                }
                if(t==0)break;
                if(ct==t)c++;
                if(rt==t){
                    for(int a:{basis[rho].x,basis[rho].y}){
                        if(!hit[a]){v++;hit[a]=1;}
                    }
                    rho++;
                }
                hi=t-1;
            }
        }
        for(auto& b:bands)b.validate();
    }
};
void out(string name,Analyse& a){
    for(auto& b:a.bands){
        for(int u=0;u<=int(b.k>0);u++){
            auto& r=u?b.usable:b.all;
            cout<<name<<","<<a.n<<","<<a.ncase<<","<<a.sl<<","<<a.sr<<","<<b.k<<","<<b.l<<","<<b.u<<","<<(u?"layer":"band")<<","<<r.count<<","<<r.smallerU<<","<<r.equal<<","<<r.betterP<<","<<r.sumDelta<<","<<r.peak;
            for(auto w:{r.wU,r.wUG,r.wP,r.wPeak})cout<<","<<w.len<<","<<w.t<<","<<w.j;
            cout<<"\n";
        }
    }
}
#ifndef WINDOWS_AS_HEADER
int main(int argc,char** argv){
    if(argc!=2)return 2;
    cout<<"name,n,m,start_types,end_types,K,l,u,scope,count,U_lt_G,U_eq_G,P_lt_W,delta_sum,delta_max";
    for(string s:{"U","UE","P","peak"})cout<<","<<s<<"_len,"<<s<<"_t,"<<s<<"_j";
    cout<<"\n";
    if(string(argv[1])=="--test"){
        string id;int n;
        while(cin>>id>>n){
            vector<Event>A(n);
            for(auto& e:A)cin>>e.id>>e.a;
            Analyse a(A,false);out(id,a);
        }
    }else{
        for(string name:{"b17_CASE","b17_TIME","b19_CASE","b19_TIME","rtf_CASE","rtf_TIME"}){
            ifstream f(string(argv[1])+"/"+name+".bin",ios::binary|ios::ate);
            assert(f && f.tellg()%sizeof(Event)==0);
            int n=f.tellg()/sizeof(Event);
            assert(n>0&&n<3000000);
            vector<Event>A(n);f.seekg(0);f.read((char*)A.data(),n*sizeof(Event));assert(f);
            Analyse a(A,true);out(name,a);
        }
    }
}
#endif
