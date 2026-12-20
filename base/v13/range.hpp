struct Tree {
    int L,H;
    vector<Best> val;vector<ll> laz;
    Tree(int l,const vector<ll>& f):L(l),H(l+int(f.size())-1),val(f.size()*4+4),laz(val.size()) {build(1,L,H,f);}
    void build(int id,int l,int r,const vector<ll>& f){
        if(l==r){val[id]={f[l-L],l};return;}
        int m=(l+r)/2;
        build(id*2,l,m,f);build(id*2+1,m+1,r,f);
        val[id]=min(val[id*2],val[id*2+1]);
    }
    void add(int id,int l,int r,int a,int b,ll z){
        if(a<=l&&r<=b){val[id].first+=z;laz[id]+=z;return;}
        int m=(l+r)/2;
        if(a<=m)add(id*2,l,m,a,b,z);
        if(b>m)add(id*2+1,m+1,r,a,b,z);
        val[id]=min(val[id*2],val[id*2+1]);val[id].first+=laz[id];
    }
    void plusrange(int a,int b,ll z){
        if(a<=H&&b>=L&&a<=b)add(1,L,H,a,b,z);
    }
    Best ask(int id,int l,int r,int a,int b){
        if(a<=l&&r<=b)return val[id];
        int m=(l+r)/2;Best out{INF,-1};
        if(a<=m)out=ask(id*2,l,m,a,b);
        if(b>m)out=min(out,ask(id*2+1,m+1,r,a,b));
        out.first+=laz[id];return out;
    }
};

