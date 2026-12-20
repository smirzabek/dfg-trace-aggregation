// Inclusion bounds on all admissible blocks. No pricing index needed.
// A trace is represented solely by its first and last rows and endpoint symbols.
struct End{int f,e,x,y;};
struct Gcom{
    vector<int> p,edges;
    explicit Gcom(int n):p(n,-1),edges(n){}
    int find(int x){while(p[x]>=0){if(p[p[x]]>=0)p[x]=p[p[x]];x=p[x];}return x;}
    void push(int u,int v){
        u=find(u);v=find(v);
        if(u!=v){
            if(p[u]>p[v])swap(u,v);
            p[u]+=p[v];p[v]=u;edges[u]+=edges[v];
        }
        edges[u]++;
    }
    bool used(int x){return edges[find(x)]>0;}
    bool tree(int x){return p[x]<0&&edges[x]&&edges[x]+1==-p[x];}
    int tau(){int t=0;for(int i=0;i<(int)p.size();++i)t+=tree(i);return t;}
    int surplus(){int z=0;for(int i=0;i<(int)p.size();++i)if(p[i]<0)z+=max(0,edges[i]+p[i]);return z;}
};
struct Stats{int low,high,mandatory,possible,emin,emax,trees,hit,matching;};
struct Envelope{
    int n,m=0,s=0;vector<End> a;
    explicit Envelope(const vector<Event>& A):n(A.size()){
        for(auto e:A){m=max(m,1+int(e.id));s=max(s,1+int(e.a));}
        vector<int> first(m),last(m);
        for(int i=0;i<n;i++){
            if(first[A[i].id]==0)first[A[i].id]=i+1;
            last[A[i].id]=i+1;
        }
        for(int j=1;j<=n;j++){
            auto e=A[j-1];int f=first[e.id];
            if(f==j)a.push_back({f,last[e.id],int(e.a),int(A[last[e.id]-1].a)+s});
        }
        assert((int)a.size()==m);
    }
    Stats region(int a0,int b,int p,int q)const{
        Gcom I(2*s),J(2*s);
        auto start=upper_bound(a.begin(),a.end(),a0,[](int x,End e){return x<e.f;});
        auto stop=upper_bound(start,a.end(),q,[](int x,End e){return x<e.f;});
        int nx=0,ny=0;
        for(auto it=start;it!=stop;++it)if(it->e<=q){
            J.push(it->x,it->y);ny++;
            if(it->f>b&&it->e<=p){I.push(it->x,it->y);nx++;}
        }
        vector<int> hit(2*s);
        for(int x=0;x<s;x++)if(I.used(x))hit[J.find(x)]=1;
        int forced=0;
        for(int x=0;x<2*s;x++)if(hit[x]&&J.tree(x))forced++;
        vector<vector<int>> g(s);
        for(auto it=start;it!=stop;++it)if(it->e<=q&&!I.used(it->x)&&!I.used(it->y))
            g[it->x].push_back(it->y-s);
        vector<int> mate(s,-1),mark(s,-1);
        int mu=0;
        for(int x=0;x<s;x++)if(!g[x].empty()){
            function<bool(int)> augment=[&](int v){
                if(mark[v]==x)return false;
                mark[v]=x;
                for(int y:g[v])if(mate[y]<0||augment(mate[y])){mate[y]=v;return true;}
                return false;
            };
            mu+=augment(x);
        }
        int t=I.tau(),ei=I.surplus(),ej=J.surplus();
        return {min(ei,forced),min(ej,t+mu),nx,ny,ei,ej,t,forced,mu};
    }
    vector<pair<int,int>> bins(int r,int K,int l,int u,int h)const{
        int f=max(r*l,n-(K-r)*u),e=min(r*u,n-(K-r)*l);
        assert(f<=e);vector<pair<int,int>> z;
        for(int i=0;i<h;i++){
            int x=f+i*(e-f+1)/h,y=f+(i+1)*(e-f+1)/h-1;
            if(x<=y)z.emplace_back(x,y);
        }
        return z;
    }
    vector<pair<int,int>> box(int K,int l,int u,int h,ostream* out=nullptr,string name="")const{
        vector<pair<int,int>> z;
        for(int r=1;r<=K;r++){
            int mn=n+1,mx=-1,nc=0,zero=0;
            for(auto [A,B]:bins(r-1,K,l,u,h))for(auto [P,Q]:bins(r,K,l,u,h)){
                if(Q-A<l||P-B>u)continue;
                int a0=max(A,P-u),b=min(B,Q-l),p=max(P,A+l),q=min(Q,B+u);
                assert(a0<=b&&p<=q);
                auto v=region(a0,b,p,q);
                assert(0<=v.low&&v.low<=v.high);
                mn=min(mn,v.low);mx=max(mx,v.high);nc++;
                zero+=v.high==0;
                if(out&&h==1)*out<<name<<","<<K<<","<<r<<","<<a0<<","<<b<<","<<p<<","<<q<<","<<v.mandatory<<","<<v.possible<<","<<v.emin<<","<<v.emax<<","<<v.trees<<","<<v.hit<<","<<v.matching<<","<<mn<<","<<mx<<"\n";
            }
            assert(mn<=mx&&nc>=zero);
            z.emplace_back(mn,mx);
        }
        return z;
    }
};
struct NetRange{
    int lo=0,hi=0,peaklo=0,peakhi=0;
    explicit NetRange(const vector<pair<int,int>>& z,int fee=0){
        for(auto [x,y]:z){lo+=max(0,16*x-fee);hi+=max(0,16*y-fee);peaklo=max(peaklo,16*x);peakhi=max(peakhi,16*y);}
    }
};

