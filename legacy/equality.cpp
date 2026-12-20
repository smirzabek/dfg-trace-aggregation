// Compare each endpoint decision with complete enumeration of block subsets,
// all admissible partitions, and both H0 and H1 byte schemes.
#define TEST_ONLY
#include "v13/limits.cpp"
using ll=long long;
struct Stat{
 ll logs=0,intervals=0,selections=0,plans=0,settings=0,checks=0,yes=0,unclear=0,
    joint=0,two=0,nontrivial=0,above[2]={},upper[2]={},lift[2]={},strict[2]={};
 void show(string name){
    cout<<name;for(ll x:{logs,intervals,selections,settings,plans,checks,yes,unclear,joint,two,nontrivial,above[0],upper[0],lift[0],strict[0],above[1],upper[1],lift[1],strict[1]})cout<<","<<x;
    cout<<"\n";
 }
};
#include "v13/enum.hpp"
bool displayed=false;
void verify(const Log& a,Stat& s,bool sample=false){
    int n=a.size();assert(n<N0);
    Index z(n,endpoints(a));
    Block B[N0][N0]{};
    for(int t=0;t<n;t++)for(int j=t+1;j<=n;j++)B[t][j]=oracle(a,t,j,s);
    ++s.logs;
    for(int k=1;k<=n;k++)for(int l=1;k*l<=n;l++)for(int u=(n+k-1)/k;u<=n;u++){
        if(sample&&!(l==n/k&&u==(n+k-1)/k)&&!(l==1&&u==n&&k<=4))continue;
        s.settings++;int price[2]={large,large},win[2]={-1,-1};int low=n+1,high=0,base[2]={large,large},cost[2][N0]{};
        vector<int> v{0},stage(k,n+1);
        for(int b=0;b<2;b++)for(int q=0;q<=k;q++)cost[b][q]=large;
        function<void(int)> visit=[&](int r){
            if(!r){
                ++s.plans;vector<int> savings;
                int w[2]={};
                for(int i=0;i<k;i++){
                    Block b=B[v[i]][v[i+1]];
                    savings.push_back(b.w-b.p);
                    stage[i]=min(stage[i],savings.back());
                    for(int bit:{0,1})w[bit]+=b.base(bit);
                }
                sort(savings.rbegin(),savings.rend());
                low=min(low,savings[0]);high=max(high,savings[0]);
                // Maximum local saving among ALL minimizers of the W cost.
                for(int bit=0;bit<2;bit++) {
                    if(w[bit]<price[bit]) {price[bit]=w[bit];win[bit]=-1;}
                    if(w[bit]==price[bit])win[bit]=max(win[bit],savings[0]);
                }
                int delta=0;
                for(int q=0;q<=k;q++){
                    if(q)delta+=16*savings[q-1];
                    for(int bit:{0,1})cost[bit][q]=min(cost[bit][q],w[bit]-delta);
                }
                return;
            }
            int t=v.back();
            for(int j=max(t+l,n-(r-1)*u);j<=min(t+u,n-(r-1)*l);j++){
                v.push_back(j);visit(r-1);v.pop_back();
            }
        };
        visit(k);
        auto range=range_of_peaks(z,k,l,u);
        assert(range==make_pair(low,high));
        if(low)++s.yes;
        if(high>0&&low==0)++s.unclear;
        if(high>=2)++s.two;
        int coarse=*max_element(stage.begin(),stage.end());
        if(low>coarse){
            ++s.joint;
            if(!displayed){
                cerr<<"joint: "<<n<<" "<<k<<" "<<l<<" "<<u<<" "<<low<<" "<<high<<"\n";
                for(auto e:a)cerr<<e.id<<"/"<<e.label<<" ";
                cerr<<"\n";displayed=true;
            }
        }
        for(int k0=1;k0<=z.s+1;k0++){
            auto y=decide(z,k,l,u,k0);s.checks++;
            assert(y==make_pair(low>=k0,high>=k0));
        }
        for(int bit:{0,1}){
            int num=0,den=1;base[bit]=cost[bit][0];
            for(int q=1;q<=k;q++){
                int profit=base[bit]-cost[bit][q];
                if(profit*den>num*q){num=profit;den=q;}
            }
            assert(price[bit]==base[bit] && win[bit]>=low);
            assert(16*win[bit]*den<=num&&num<=16*high*den);
            assert((num==16*high*den)==(win[bit]==high));
            s.above[bit]+=(high>0);
            s.upper[bit]+=(high>0 && win[bit]==high);
            s.lift[bit]+=(win[bit]>low);
            s.strict[bit]+=(16*win[bit]*den<num);
            if(16*low*den<num&&num<16*high*den)++s.nontrivial;
        }
    }
}
int main(){
 cout<<"group,logs,blocks,subsets,settings,plans,threshold_checks,forced_positive,undecided_at_zero,strict_minimax,peak_ge_2,interior_h_H0_H1,mplus_pos_H0,eq_pos_H0,lift_H0,strict_H0,mplus_pos_H1,eq_pos_H1,lift_H1,strict_H1\n";
 for(int n=1;n<=6;n++){
    Log a(n);Stat s;
    function<void(int,int)> gen=[&](int pos,int used){
        if(pos==n){verify(a,s);return;}
        for(int id=0;id<=used;id++)for(int y=0;y<2;y++){
            a[pos]={id,y,pos};gen(pos+1,max(id+1,used));
        }
    };
    gen(0,0);s.show("binary_"+to_string(n));
 }
 Stat b;
 for(string w:{"ABAACCAC","AAAABC","AAAAABBC","BAAAAB","AAABAAAB","AAABAAABBB","AAAABCAAABC","AAABBBBAAA","AAABAAABAAAB"}){
    Log a;for(char y:w)a.push_back({int(a.size()),y-'A',int(a.size())});
    verify(a,b);
 }
 for(string w:{"AABAAA","AAABAA"}){
    Log a;int j=0;
    for(int t=1;t<=10;t++)if(t<=4||t==6||t==7)a.push_back({0,w[j++]-'A',t});
    else a.push_back({t==5?1:t-6,t==10,t});
    verify(a,b);
 }
 b.show("targeted");
 Stat q;mt19937 rng(17122026);
 for(int z=0;z<400;z++){
    int n=7+rng()%6,used=0;Log a;
    for(int j=0;j<n;j++){
        int id=rng()%(used+1);
        if(!used||rng()%2==0)id=used;
        used=max(id+1,used);a.push_back({id,int(rng()%4),j});
    }
    verify(a,q,true);
 }
 q.show("random_17122026");
}
