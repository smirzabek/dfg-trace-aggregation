// h=0 only. Unit = one 16-byte record. Caller supplies the original endpoint index.
// W on one P-optimal partition, excluding the common header. Delta from
// index updates equals min(xi,tau). A single strictly better block is enough
// to make this cheap equality certificate inconclusive.
bool equal_cost(const IX& z,const vector<int>& cuts){
    for(int r=1;r<(int)cuts.size();r++){
        int t=cuts[r-1],xi=0,tau=0;
        for(int j=t+1;j<=cuts[r];j++){
            auto [f,x,y,h]=z.c[j];
            if(f<=t)continue;
            xi+=(h>t);
            tau+=(x<=t)+(y<=t)-(h<=t);
        }
        assert(tau>=0);
        if(xi&&tau)return false;
    }
    return true;
}
// One sweep per layer. Among all minimum-P predecessors, retain the
// smallest tau and the largest index eligible for a zero-loss prefix.
// The cut for traceback is the smallest minimizer, independent of the flag.
namespace joint {
const int inf=1000000000;
struct Node{
    int p,cut,minTau,lastClean;
    void shift(int cost,int tau){ p+=cost;if(minTau!=inf)minTau+=tau; }
};
Node join(Node a,Node b){
    if(a.p!=b.p)return a.p<b.p?a:b;
    return {a.p,min(a.cut,b.cut),min(a.minTau,b.minTau),max(a.lastClean,b.lastClean)};
}
struct Tree{
    int L,H;
    vector<Node> val;
    vector<int> price,trees;
    Tree(int low,const vector<int>& cost,const vector<char>& clean):
        L(low),H(L+(int)cost.size()-1),val(4*cost.size()+4),price(val.size()),trees(val.size()){
        build(1,L,H,cost,clean);
    }
    void build(int u,int a,int b,const vector<int>& cost,const vector<char>& clean){
        if(a==b){
            bool ok=clean[a-L];val[u]={cost[a-L],a,ok?0:inf,ok?a:-1};return;
        }
        int m=(a+b)/2;build(u*2,a,m,cost,clean);build(2*u+1,m+1,b,cost,clean);
        val[u]=join(val[u*2],val[u*2+1]);
    }
    void inc(int u,int a,int b,int x,int y,int dp,int dt){
        if(x<=a&&b<=y){val[u].shift(dp,dt);price[u]+=dp;trees[u]+=dt;return;}
        int m=(a+b)/2;
        if(x<=m)inc(2*u,a,m,x,y,dp,dt);
        if(y>m)inc(2*u+1,m+1,b,x,y,dp,dt);
        val[u]=join(val[2*u],val[2*u+1]);val[u].shift(price[u],trees[u]);
    }
    void add(int x,int y,int dp,int dt){if(x<=y&&y>=L&&x<=H)inc(1,L,H,x,y,dp,dt);}
    Node ask(int u,int a,int b,int x,int y){
        if(x<=a&&b<=y)return val[u];
        int m=(a+b)/2;Node d;
        if(y<=m)d=ask(2*u,a,m,x,y);
        else if(x>m)d=ask(2*u+1,m+1,b,x,y);
        else d=join(ask(2*u,a,m,x,y),ask(2*u+1,m+1,b,x,y));
        d.shift(price[u],trees[u]);return d;
    }
};
Plan solve(const IX& z,const vector<int>& inc,int K,int lo,int hi,int& gain){
    int n=z.n,L=0,H=0;
    vector<int> prev{0},low{0};vector<char> clean{1};
    vector<vector<int>> pred(K+1);
    for(int r=1;r<=K;r++){
        int p=max(r*lo,n-(K-r)*hi),q=min(r*hi,n-(K-r)*lo);
        vector<int> now(q-p+1);vector<char> next(now.size());pred[r].resize(now.size());
        Tree tr(L,prev,clean);
        int peak=0; // t >= L, so all earlier discards are irrelevant
        for(int j=L+1;j<=q;j++){
            tr.add(inc[j],j-1,1,0);
            auto [f,x,y,h]=z.c[j];
            if(f){
                tr.add(0,h-1,-1,0);peak=max(peak,h);
                tr.add(h,f-1,0,-1);tr.add(x,f-1,0,1);tr.add(y,f-1,0,1);
            }
            if(j<p)continue;
            Node v=tr.ask(1,L,H,max(L,j-hi),min(H,j-lo));
            assert(v.minTau>=0);
            now[j-p]=v.p;pred[r][j-p]=v.cut;
            next[j-p]=(v.minTau==0||v.lastClean>=peak);
        }
        prev.swap(now);clean.swap(next);low.push_back(p);L=p;H=q;
    }
    vector<int> cuts(K+1);cuts[K]=n;
    for(int r=K;r>0;r--)cuts[r-1]=pred[r][cuts[r]-low[r]];
    gain=!clean[0];return {16LL*(K+prev[0]),cuts};
}
}
struct Answer{
    Plan p{-1,{}}; int sign=-2,eq=-2,path=-2,full=0;
    long long local_ns=0,path_ns=0,w_ns=0;
};
Answer decision(char method,const IX& z,const vector<int>& inc,int K,int lo,int hi){
    Answer a;
    auto screen=[&](){
        auto t=Clock::now();auto [all,any]=edgeonly::decide(z,K,lo,hi,1);
        a.sign=a.path=all?1:any?-1:0;a.path_ns=elapsed(t,Clock::now());
    };
    if(method=='J'){a.p=joint::solve(z,inc,K,lo,hi,a.sign);return a;}
    if(method=='H')screen();
    a.p=optimize(z,inc,K,lo,hi,true);
    if(method=='P')return a;
    if(method=='L'||method=='C'){
        auto t=Clock::now();a.eq=equal_cost(z,a.p.cut);
        a.local_ns=elapsed(t,Clock::now());
        if(a.eq)a.sign=0;
        else if(method=='C')screen();
    }
    if(a.sign<0){
        auto t=Clock::now();a.full=1;
        auto w=optimize(z,inc,K,lo,hi,false);
        assert(w.bytes>=a.p.bytes);a.sign=w.bytes>a.p.bytes;
        a.w_ns=elapsed(t,Clock::now());
    }
    return a;
}
