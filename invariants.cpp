// Adversarial tests. The oracle reconstructs components by graph search for each
// interval. It does not use a dynamic basis, a rank operation or a segment tree.
#include <bits/stdc++.h>
#define TEST_ONLY
#include "v13/limits.cpp"
using namespace std;
pair<int,int> graph_oracle(const vector<Event>& a,const vector<int>& first,const vector<int>& last,int t,int j,int s){
    vector<vector<int>> adj(2*s);
    for(int id=0;id<int(first.size());id++){
        int f=first[id],q=last[id];
        if(t>=f || q>j)continue;
        int x=a.at(f-1).label,y=s+a.at(q-1).label;
        adj[x].push_back(y);adj[y].push_back(x);
    }
    int tau=0,xi=0;
    vector<bool> used(2*s);
    for(int i=0;i<2*s;i++)if(!used[i]&&!adj[i].empty()){
        vector<int> q{i};used[i]=true;int twice=0;
        for(int k=0;k<int(q.size());k++){
            int x=q[k];twice+=adj[x].size();
            for(int y:adj[x])if(!used[y]){q.push_back(y);used[y]=true;}
        }
        int e=twice/2-int(q.size());
        assert(twice%2==0&&e>=-1);tau+=(e<0);xi+=max(0,e);
    }
    return {tau,xi};
}
int main(){
    mt19937 gen(17122026);
    cout<<"order,logs,blocks,settings,checks,replaced,rejected,positive_blocks,peak,errors\n";
    for(string mode:{"consecutive","nested","shuffled"}){
        int cases=240,blocks=0,configs=0,checks=0,replaced=0,rejected=0,positive=0,peak=0;
        for(int run=0;run<cases;run++){
            int m=2+gen()%43,n=2*m,s=1+gen()%8;
            vector<int> ids;
            if(mode=="consecutive"){
                for(int i=0;i<m;i++){ids.push_back(i);ids.push_back(i);}
            }else{
                for(int i=0;i<m;i++)ids.push_back(i);
                for(int i=m-1;i>=0;i--)ids.push_back(i);
                if(mode=="shuffled"){
                    for(int j=n-1;j>0;j--)swap(ids[j],ids[gen()%(j+1)]);
                }
            }
            vector<int> first(m),last(m);vector<Event>a;
            for(int id:ids){
                int k=int(a.size())+1;
                if(!first[id])first[id]=k;
                last[id]=k;a.push_back({id,int(gen()%s),k});
            }
            Index z(n,endpoints(a));vector<int> T(n),X(n);
            vector<vector<int>> d(n,vector<int>(n+1));
            for(int j=1;j<=n;j++){
                auto [f,x,y,h]=z.c[j];replaced+=h>0&&h<f;rejected+=f&&h==f;
                for(int t=0;t<j;t++){
                    if(f){
                        X[t]+=(h>t);T[t]+=(x<=t&&t<f)+(y<=t&&t<f)-(h<=t&&t<f);
                    }
                    auto result=graph_oracle(a,first,last,t,j,s);
                    assert(result==make_pair(T[t],X[t]));
                    d[t][j]=min(result.first,result.second);positive+=d[t][j]>0;
                    peak=max(peak,d[t][j]);blocks++;
                }
            }
            set<tuple<int,int,int>> cfg{{1,n,n},{n,1,1},{2,1,n}};
            for(int K=2;K<=min(n,7);K++){
                cfg.emplace(K,n/K,(n+K-1)/K);
                cfg.emplace(K,1+gen()%(n/K),n-int(gen()%(n-(n+K-1)/K+1)));
            }
            for(auto [K,l,u]:cfg){
                vector<int> lo(n+1,n+1),hi(n+1,-1);
                lo[0]=hi[0]=0;
                for(int r=1;r<=K;r++){
                    vector<int> a1(n+1,n+1),a2(n+1,-1);
                    for(int t=0;t<=n-l;t++)if(hi[t]>=0)
                        for(int j=t+l;j<=min(t+u,n);j++){
                            a1[j]=min(a1[j],max(lo[t],d[t][j]));
                            a2[j]=max(a2[j],max(hi[t],d[t][j]));
                        }
                    lo.swap(a1);hi.swap(a2);
                }
                assert(hi[n]>=lo[n]&&range_of_peaks(z,K,l,u)==make_pair(lo[n],hi[n]));configs++;
                for(int k=1;k<=s+1;k++){
                    assert(decide(z,K,l,u,k)==make_pair(lo[n]>=k,hi[n]>=k));checks++;
                }
            }
        }
        cout<<mode<<","<<cases<<","<<blocks<<","<<configs<<","<<checks<<","<<replaced<<","<<rejected<<","<<positive<<","<<peak<<",0\n";
    }
}

