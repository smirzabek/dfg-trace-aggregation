// Every edge is labelled. Verify the matching and joint bounds without the log DP.
#include <iostream>
#include <cassert>
#include <algorithm>
#include <vector>
#include <functional>
using namespace std;
struct G{int nodes=0,xi=0;vector<int> trees;int t()const{return trees.size();}int gain()const{return min(t(),xi);}};
void family(string type,int n,int copies,int extra){
    vector<int> edge;
    for(int u=0;u<n;u++)for(int v=n;v<2*n;v++)
        for(int i=0;i<copies+(u==0&&v==n?extra:0);i++)edge.push_back((1<<u)|(1<<v));
    int m=edge.size(),l=1<<m;
    vector<G> a(l);
    for(int x=0;x<l;x++){
        vector<pair<int,int>> c;
        for(int i=0;i<m;i++)if(x&(1<<i)){
            int e=1,z=edge[i];a[x].nodes|=z;
            vector<pair<int,int>> next;
            for(auto [v,k]:c)if(z&v){z|=v;e+=k;}else next.emplace_back(v,k);
            next.emplace_back(z,e);c.swap(next);
        }
        for(auto [v,k]:c){
            if(k+1==__builtin_popcount(v))a[x].trees.push_back(v);
            a[x].xi+=max(0,k-__builtin_popcount(v));
        }
    }
    vector<int> avoid(1<<(2*n)),matching(l);
    for(int v=0;v<int(avoid.size());v++)for(int i=0;i<m;i++)if(!(v&edge[i]))avoid[v]|=1<<i;
    for(int i=1;i<l;i++){
        if(__builtin_popcount(a[i].nodes)==2*__builtin_popcount(i))matching[i]=__builtin_popcount(i);
        else for(int s=i;s;s&=s-1)matching[i]=max(matching[i],matching[i^(s&-s)]);
    }
    long long regions=0,cases=0,slack=0,one=0,two=0;
    for(int j=0;j<l;j++)for(int i=j;;i=(i-1)&j){
        regions++;int mind=m,maxd=0,tlo=m,thi=0;
        for(int z=j^i;;z=(z-1)&(j^i)){
            const auto &x=a[i|z];cases++;
            mind=min(mind,x.gain());maxd=max(maxd,x.gain());tlo=min(tlo,x.t());thi=max(thi,x.t());
            if(!z)break;
        }
        int free=j&avoid[a[i].nodes],d=0;
        for(int v:a[j].trees)if(v&a[i].nodes)d++;
        assert(tlo==d&&thi==a[i].t()+matching[free]&&mind==min(d,a[i].xi));
        int U=min(a[j].xi,thi);assert(maxd<=U);slack+=maxd<U;one+=maxd>0;two+=maxd>=2;
        vector<int> choices=a[i].trees;
        for(int t=free;t;t&=t-1)choices.push_back(edge[__builtin_ctz(t)]);
        int high=0;
        function<void(int,int,int)> search=[&](int b,int v,int q){
            int xi=a[j&avoid[v]].xi;
            high=max(high,min(q,xi));
            if(high==U||xi<=high)return;
            for(int k=b;k<int(choices.size());k++)if(!(choices[k]&v))
                search(k+1,v|choices[k],q+1);
        };
        search(0,0,0);assert(high==maxd);
        if(!i)break;
    }
    cout<<type<<","<<m<<","<<regions<<","<<cases<<","<<one<<","<<two<<","<<slack<<",0\n";
}
int main(){
    cout<<"family,labelled_edges,intervals,subgraphs,positive_possible,at_least_two,loose_16a,joint_errors\n";
    family("K22_double",2,2,0);family("K33",3,1,0);
    family("K22_triple",2,3,0);family("K33_plus3_on_00",3,1,3);
}
