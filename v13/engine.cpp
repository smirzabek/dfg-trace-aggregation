// C_q is the minimum BEFORE any extra fee, designating exactly q blocks
// for P. P may fall back to W with the same length. q=0 gives A, q=K gives R.
#include "candidate.hpp"
#include "range.hpp"
#include <sstream>
#include <random>
#include <set>
#include <iomanip>
#include <functional>
struct Plan{ll cost=INF;vector<int> cut;string use;};
vector<Plan> profile(const Index& d,int K,int lo,int hi,bool bit,bool all){
    int n=d.n;
    assert(K>0&&lo>0&&K*lo<=n&&n<=K*hi);
    vector<int> low(K+1),high(K+1);
    vector<vector<ll>> prev{{0}};
    vector<vector<vector<int>>> par(K+1);
    for(int r=1;r<=K;r++){
        int L=low[r-1],H=high[r-1];
        int l=low[r]=max(r*lo,n-(K-r)*hi),u=high[r]=min(r*hi,n-(K-r)*lo);
        par[r].resize(r+1);
        vector<vector<ll>> now(r+1);
        for(int q=0;q<=r;q++){
            if(!all&&q&&q!=r)continue;
            auto& dest=now[q]; auto& way=par[r][q];
            dest.assign(u-l+1,INF);way.assign(dest.size(),0);
            // Sweep U and G, then P. For equal rounded lengths prefer W.
            for(int mode=0;mode<=2;mode++){
                int part=mode==2;
                if(q<part||q-part>=r)continue;
                Tree tree(L,prev[q-part]);
                for(int j=L+1;j<=u;j++){
                    tree.plusrange(d.b[j],j-1,128);
                    if(bit)tree.plusrange(d.p[j],j-1,1);
                    if(mode==1&&d.f[j]){
                        tree.plusrange(0,d.f[j]-1,-128);
                        tree.plusrange(d.alpha[j],d.f[j]-1,128);
                        tree.plusrange(d.beta[j],d.f[j]-1,128);
                    }
                    if(part&&d.h[j])tree.plusrange(0,d.h[j]-1,-128);
                    if(j<l)continue;
                    int a=max(L,j-hi),b=min(H,j-lo);assert(a<=b);
                    auto x=tree.ask(1,L,H,a,b);
                    ll bits=8*((x.first+7)/8);
                    if(bits<dest[j-l]){
                        dest[j-l]=bits;
                        way[j-l]=part?-x.second-1:x.second;
                    }
                }
            }
        }
        prev.swap(now);
    }
    vector<Plan> ans(K+1);
    for(int q=0;q<=K;q++){
        if(!all&&q&&q!=K)continue;
        auto& a=ans[q];a.cost=prev[q][0]/8+16*K;
        a.cut.resize(K+1);a.cut[K]=n;
        a.use=string(K,'W');
        int c=q;
        for(int r=K;r>0;r--){
            int t=par[r][c][a.cut[r]-low[r]];
            if(t<0){c--;a.use[r-1]='P';t=-t-1;}
            a.cut[r-1]=t;
            assert(a.cut[r]-t>=lo&&a.cut[r]-t<=hi);
        }
        assert(!c&&!a.cut.front());
    }
    return ans;
}
struct Params{
    int k,l,u;
    Params(int n,int a):k(a),l(90*n/(100*k)),u((110*n+100*k-1)/(100*k)){}
};
vector<Event> getdata(string dir,string name){
    ifstream f(dir+"/input/"+name+".bin",ios::binary|ios::ate);
    assert(f&&f.tellg()>0&&f.tellg()%sizeof(Event)==0);
    int n=f.tellg()/sizeof(Event);vector<Event>A(n);f.seekg(0);f.read((char*)A.data(),n*sizeof(Event));assert(f);
    return A;
}
string cuts(const vector<int>& c){
    ostringstream z;int i=0;for(int v:c)z<<(i++?" ":"")<<v;
    return z.str();
}
vector<Plan> adaptive(const Index& d,const Params& s,int bit,ll R){
    auto a=profile(d,s.k,s.l,s.u,bit,false);
    assert(a.back().cost==R&&a.front().cost>=R);
    if(a.front().cost!=R){
        auto full=profile(d,s.k,s.l,s.u,bit,true);
        assert(a.front().cost==full.front().cost&&R==full.back().cost);
        for(int i=1;i<=s.k;i++)assert(full[i-1].cost>=full[i].cost);
        return full;
    }
    for(int q=1;q<s.k;q++){a[q]=a[0];fill_n(a[q].use.begin(),q,'P');}
    return a;
}
void runone(string dir,string name){
    auto A=getdata(dir,name);Index d(A);
    ofstream out(dir+"/results/"+name+"_plans.csv");
    out<<"name,K,l,u,H1,q,bytes,modes,cuts\n";
    for(int K:{8,10})for(int bit:{0,1}){
        Params s(d.n,K);
        auto marked=solve(d,K,s.l,s.u,bit);
        auto a=adaptive(d,s,bit,marked[0].value);
        auto write=[&](int q,ll cost,string mode,const vector<int>& v){
            out<<name<<","<<K<<","<<s.l<<","<<s.u<<","<<bit<<","<<q<<","<<cost<<","<<mode<<","<<cuts(v)<<"\n";
        };
        assert(marked[1].value>=0?min(marked[1].value,a[0].cost)==a[K].cost:a[0].cost==a[K].cost);
        for(int q=0;q<=K;q++)write(q,a[q].cost,a[q].use,a[q].cut);
        write(-1,marked[1].value,string(K,'P'),marked[1].cuts);
        cerr<<name<<" "<<K<<" "<<bit<<" "<<a.front().cost<<" "<<a.back().cost<<" "<<marked[1].value<<" "<<a.front().cost-a.back().cost<<"\n";
        out.flush();
    }
}
#ifndef NO_MAIN
int main(int argc,char** argv){
    assert(argc==3);runone(argv[1],argv[2]);
}
#endif

