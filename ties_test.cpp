// Every split of every 5..10 letter word over three activities.
// Each occurrence denotes a different trace. Explicitly enumerate retained
// vs aggregated choices independently of the sweep and the end-position index.
#include "common.hpp"
using Cost=pair<int,int>;
map<vector<int>,Cost> cache;
Cost cost(vector<int> v){
    if(cache.count(v))return cache.at(v);
    int n=v.size(),u=n,g=n,p=n;
    for(int mask=1;mask<(1<<n);mask++){
        int x=0;for(int i=0;i<n;i++)if((mask>>i)&1)x|=1<<v[i];
        int c=n-__builtin_popcount(mask)+2*__builtin_popcount(x);
        p=min(p,c);if(mask+1==(1<<n))g=c;
    }
    return cache[v]={16*(1+min(u,g)),16*(1+p)};
}
int main(){
    cout<<"length,words,cuts,gain,ambiguous_optima,miss_if_stop,combo_fallback\n";
    for(int n=5;n<=10;n++){
        int words=1;for(int j=0;j<n;j++)words*=3;
        int amb=0,bad=0,pos=0,fallback=0;
        for(int v=0;v<words;v++){
            vector<int> labels;V a;
            for(int i=0,q=v;i<n;i++,q/=3){labels.push_back(q%3);a.push_back({i,q%3,i});}
            int w=INT_MAX,p=INT_MAX,wFirst=0,wHi=0,wLo=0,cut=-1;
            for(int t=2;t<=n-2;t++){
                auto [x,y]=cost(vector<int>(labels.begin(),labels.begin()+t));
                auto [j,k]=cost(vector<int>(labels.begin()+t,labels.end()));
                w=min(w,x+j);
                if(y+k<p){p=y+k;wFirst=wHi=wLo=x+j;cut=t;}
                else if(y+k==p){wHi=max(wHi,x+j);wLo=min(wLo,x+j);}
            }
            amb+=wLo==p&&wHi>p;bad+=p==w&&wFirst>p;pos+=p<w;
            IX z(n,edgeonly::endpoints(a));auto b=increments(a,n);
            for(char m:string("LCJ")){
                Answer ans=decision(m,z,b,2,2,n-2);
                assert(ans.sign==(p<w)&&ans.p.bytes==p&&ans.p.cut[1]==cut);
                if(m=='C')fallback+=ans.full;
                if(m!='J')assert(ans.eq==(wFirst==p));
            }
        }
        cout<<n<<','<<words<<','<<(n-3)*words<<','<<pos<<','<<amb<<','<<bad<<','<<fallback<<'\n';
    }
}
