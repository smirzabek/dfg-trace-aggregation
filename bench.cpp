#include "common.hpp"
Counts scan(const V& a,int M){
    Counts f;vector<I> last(M,START);
    for(auto e:a){++f[key(last[e.id],e.label)];last[e.id]=e.label;}
    for(auto v:last)if(v!=START)++f[key(v,END)];
    return f;
}
// LPT, least load, ties by worker and then source trace ID. Stable within traces.
vector<int> whole(V& a,const vector<int>& sizes,int K){
    vector<int> id(sizes.size()),owner(sizes.size()),load(K);
    iota(id.begin(),id.end(),0);
    stable_sort(id.begin(),id.end(),[&](int x,int y){return sizes[x]>sizes[y];});
    for(int c:id){
        int r=min_element(load.begin(),load.end())-load.begin();
        owner[c]=r;load[r]+=sizes[c];
    }
    vector<int> cut{0};for(int x:load){assert(x);cut.push_back(cut.back()+x);}
    auto next=cut;V b(a.size());for(auto e:a)b[next[owner[e.id]]++]=e;
    a.swap(b);return cut;
}
int main(int argc,char**argv){
    assert(argc==10);
    string source=argv[1],file=argv[2],name=argv[3],hash=argv[5],methods=argv[6];
    auto ref=oracle(argv[4]);int K=stoi(argv[7]),rounds=stoi(argv[8]),seed=stoi(argv[9]);
    bool tm=name.find("_TIME")!=string::npos;
    if(source=="prepare"){
        V a=Reader().read(file);ofstream f(methods,ios::binary);
        f.write((char*)a.data(),a.size()*sizeof(Row));assert(f);
        order_rows(a,false);assert(digest(a)==hash);
        return 0;
    }
    assert(source=="table"||source=="xes");
    string seq=methods;mt19937 g(seed);shuffle(seq.begin(),seq.end(),g);
    vector<int> canon;int expected=-1;
    for(int r=0;r<=rounds;r++){
        if(r>1)rotate(seq.begin(),seq.begin()+1,seq.end());
        for(char m:seq){
            auto t0=Clock::now();
            V a=source=="table"?binary(file):Reader().read(file);
            auto t1=Clock::now();
            auto sizes=order_rows(a,tm);
            auto t2=Clock::now();
            int n=a.size(),l=9*n/(10*K),u=(11*n+10*K-1)/(10*K);
            Answer ans;
            if(m=='T')ans.p.cut=whole(a,sizes,K);
            else if(m=='F'){for(int j=0;j<=K;j++)ans.p.cut.push_back(j*n/K);}
            else if(m!='S'){
                IX z(n,edgeonly::endpoints(a));auto inc=increments(a,sizes.size());
                ans=decision(m,z,inc,K,l,u);
            }
            auto t3=Clock::now();
            vector<Packet> packets;Output out;
            if(m=='S')out.counts=scan(a,sizes.size());
            else packets=execute(a,sizes,ans.p.cut);
            auto t4=Clock::now();if(m!='S')out=reconstruct(packets);
            auto t5=Clock::now();
            assert(out.counts==ref);
            if(!r&&m!='T')assert(digest(a)==hash);
            if(ans.p.bytes>=0){
                assert(ans.p.bytes==out.reply);
                if(canon.empty())canon=ans.p.cut;
                assert(canon==ans.p.cut);
            }
            if(ans.sign>=0){if(expected<0)expected=ans.sign;assert(ans.sign==expected);}
            if(!r)continue;
            int mn=n,mx=0,moved=0;
            if(m!='S'){
                for(int k=0;k<K;k++){
                    int w=ans.p.cut[k+1]-ans.p.cut[k];mn=min(mn,w);mx=max(mx,w);
                }
                if(m!='T')assert(mn>=l&&mx<=u);
                if(m=='T')moved=n; // rows copied to a new buffer, not extra network bytes
            }
            cout<<source<<','<<name<<','<<K<<','<<r<<','<<seq<<','<<m<<','<<ans.sign<<','<<ans.eq<<','<<ans.path<<','<<ans.full<<','<<out.reply<<','<<(m=='S'?0:16LL*n+8*K)<<','<<elapsed(t0,t1)<<','<<elapsed(t1,t2)<<','<<elapsed(t2,t3)<<','<<ans.local_ns<<','<<ans.path_ns<<','<<ans.w_ns<<','<<elapsed(t3,t4)<<','<<elapsed(t4,t5)<<','<<elapsed(t0,t5)<<','<<mn<<','<<mx<<','<<(m=='S'?-1:int(mn>=l&&mx<=u))<<','<<moved<<",1,";
            for(int k:ans.p.cut)cout<<k<<" ";
            cout<<"\n";
        }
    }
}
