#include "common.hpp"
pair<int,int> brute(const V& a,int i,int j){
    map<int,vector<int>> local;
    set<pair<int,int>> f;
    set<int> outside;
    for(int r=0;r<int(a.size());r++){
        int id=a[r].id,b=a[r].label;
        if(r<i||r>=j){outside.insert(id);continue;}
        auto& t=local[id];
        if(!t.empty()) f.emplace(t.back(),b);
        t.push_back(b);
    }
    vector<pair<int,int>> end;
    for(auto& [id,t]:local) if(!outside.count(id)) end.emplace_back(t.front(),t.back());
    int u=int(local.size()+f.size()+1),w=u,p=u,lim=1<<end.size();
    for(int m=1;m<lim;m++){
        set<int> x,y;int v=u;
        for(int q=0;q<int(end.size());q++)if(m>>q&1){
            x.insert(end[q].first);y.insert(end[q].second);v--;
        }
        v+=int(x.size()+y.size());p=min(p,v);
        if(m+1==lim)w=min(w,v);
    }
    return {16*w,16*p};
}
int main(){
    mt19937 g(3351729);
    int counts=0,strict=0,partitions=0;
    for(int i=0;i<=12000;i++){
        V a;
        int n=3+g()%10,K=1+g()%min(5,n),l=1+g()%(n/K),u=(n+K-1)/K;
        u+=g()%(n+1-u);
        int tags=1+g()%n;
        for(int q=0;q<n;q++)a.push_back({(int)(g()%tags),(int)(g()%3),q});
        if(i==0){
            a.clear();n=10;K=3;l=1;u=4;
            for(char s:string("AAABAAABBB"))a.push_back({(int)a.size(),s,0});
        }
        IX z(n,edgeonly::endpoints(a));auto inc=increments(a,n);
        auto pw=optimize(z,inc,K,l,u,false),pp=optimize(z,inc,K,l,u,true);
        int w=INT_MAX,p=INT_MAX,may=0,must=(1<<K)-1;bool always=true;
        map<pair<int,int>,pair<int,int>> cache;
        function<void(int,int,int,int,int)> walk=[&](int r,int t,int W,int P,int bits){
            if(r==K){
                assert(t==n);partitions++;w=min(w,W);p=min(p,P);
                may|=bits;must&=bits;always&=bits!=0;return;
            }
            int left=K-1-r;
            for(int j=max(t+l,n-left*u);j<=min(t+u,n-left*l);j++){
                auto pos=make_pair(t,j);
                if(!cache.count(pos))cache[pos]=brute(a,t,j);
                auto [x,y]=cache.at(pos);
                walk(r+1,j,W+x,P+y,bits|((x>y)<<r));
            }
        };
        walk(0,0,0,0,0);counts++;
        assert(w==pw.bytes&&p==pp.bytes);
        int v=0;
        for(int r=0;r<K;r++)v+=cache.at({pp.cut[r],pp.cut[r+1]}).second;
        assert(v==p);
        int fixedW=0;
        for(int r=0;r<K;r++)fixedW+=cache.at({pp.cut[r],pp.cut[r+1]}).first;
        assert(equal_cost(z,pp.cut)==(fixedW==p));
        for(char m:string("EHLCJ")){
            auto ans=decision(m,z,inc,K,l,u);
            assert(ans.sign==(p<w)&&ans.p.bytes==p&&ans.p.cut==pp.cut);
        }
        assert(independent(z,K,l,u)==make_pair(must,may));
        assert(edgeonly::decide(z,K,l,u,1)==make_pair(always,may!=0));
        if(always&&!must)strict++;
        if(!i)assert(always&&!must);
    }
    cout<<"examples,partitions,strict_at_zero\n"<<counts<<","<<partitions<<","<<strict<<"\n";
}
