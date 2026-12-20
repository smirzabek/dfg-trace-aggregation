struct Block {
 int d,q,u,g,p,w;
 bool gain()const{return w>p;}
 int bytes(int f)const{return 16*(p+1)+(f?(d+7)/8:0);}
 int base(int f)const{return 16*(w+1)+(f?(d+7)/8:0);}
};
using Log=vector<Event>;
constexpr int N0=17;
Block oracle(const Log&a,int t,int j,Stat& st){
 int n=a.size();int nloc=0;
 int first[N0],last[N0],inside[N0]={},prev[N0];
 fill(first,first+n,-1);fill(prev,prev+n,-1);
 bool seen[N0][N0]={};int q=0;
 for(int r=0;r<n;r++){
   int id=a[r].id,x=a[r].label;
   if(first[id]<0)first[id]=r;
   last[id]=r;
   if(t<=r&&r<j){
     nloc+=!inside[id]++;
     if(prev[id]>=0 && !seen[prev[id]][x]){seen[prev[id]][x]=true;q++;}
     prev[id]=x;
   }
 }
 unsigned left[N0]{},right[N0]{};
 int nd=0;
 for(int id=0;id<n;id++)if(first[id]>=t&&last[id]<j){
   left[nd]=1u<<a[first[id]].label;right[nd]=1u<<a[last[id]].label;++nd;
 }
 int U=nloc+q, best=U,all=U;
 for(int mask=0;mask<(1<<nd);++mask){
   unsigned s=0,z=0;
   for(int b=mask;b;b&=b-1){int at=__builtin_ctz(b);s|=left[at];z|=right[at];}
   int cost=U-__builtin_popcount(mask)+__builtin_popcount(s)+__builtin_popcount(z);
   best=min(cost,best);all=cost;
 }
 st.intervals++;st.selections+=1<<nd;
 return {nloc,q,U,all,best,min(U,all)};
}
