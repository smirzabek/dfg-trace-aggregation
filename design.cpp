// Deterministic validation matrix. No elapsed times from this binary enter benchmarks.
#include "common.hpp"
#include <zstd.h>
namespace grids {
struct Event{int64_t id,a,time;};
#include "base/v13/bounds.hpp"
}
Plan separate(const IX& z,const vector<int>& inc,int K,int lo,int hi,int mode){
    int L=0,H=0,n=z.n;vector<int> low{0};vector<long long> cost{0};
    vector<vector<int>> pred(K+1);
    for(int r=1;r<=K;r++){
        int p=max(r*lo,n-(K-r)*hi),q=min(r*hi,n-(K-r)*lo);
        vector<long long> now(q-p+1,dp::INF);pred[r].resize(now.size());
        for(int m=0;m<2;m++){
            if(mode<2&&m!=mode)continue;
            dp::Tree tr(L,cost);
            for(int j=L+1;j<=q;j++){
                tr.plusrange(inc[j],j-1,1);
                auto [f,x,y,h]=z.c[j];
                if(f&&m){tr.plusrange(0,f-1,-1);tr.plusrange(x,f-1,1);tr.plusrange(y,f-1,1);}
                if(j<p)continue;
                auto [v,t]=tr.ask(1,L,H,max(L,j-hi),min(H,j-lo));
                if(v<now[j-p]){now[j-p]=v;pred[r][j-p]=t;}
            }
        }
        cost.swap(now);L=p;H=q;low.push_back(L);
    }
    vector<int> cut(K+1);cut[K]=n;
    for(int r=K;r;r--)cut[r-1]=pred[r][cut[r]-low[r]];
    return {16*(K+cost[0]),cut};
}
using Quad=array<long long,4>;
// Make U, G, W, P on the same cuts. W ties go to U. Encode canonical order
// within the two sections, independently compress each entire worker packet.
struct Totals{Quad raw{},zip{};int split=0;};
Totals pack(const V&a,const vector<int>&lens,const vector<int>&cuts,const Counts&check){
    Totals sums;array<vector<Packet>,4> replies;vector<int> blocks(lens.size());
    for(int b=1;b<(int)cuts.size();b++){
        map<int,Tr> t;map<U,U> f;vector<Data> input;
        for(int j=cuts[b-1];j<cuts[b];j++){
            auto [c,x,ts]=a[j];
            input.push_back({htobe64(c),htonl(x),htonl(lens[c])});
            auto [it,add]=t.try_emplace(c,Tr{I(x),I(x),1});
            if(add){if(++blocks[c]==2)sums.split++;}
            else{auto&q=it->second;f[key(q.last,x)]++;q.last=x;q.n++;}
        }
        auto plain=[&](bool g){
            Packet w(1);auto cnt=f;
            for(auto [c,v]:t)if(g&&int(v.n)==lens[c]){
                ++cnt[key(START,v.first)];++cnt[key(v.last,END)];
            }else w.push_back({htobe64(c),htobe64(key(v.first,v.last))});
            w[0]={htobe64(w.size()-1),htobe64(cnt.size())};
            for(auto [k,n]:cnt)w.push_back({htobe64(k),htobe64(n)});
            return w;
        };
        Packet u=plain(false),g=plain(true),p=encode(input);
        assert(p.size()<=min(u.size(),g.size()));
        array<Packet,4> all={u,g,u.size()<=g.size()?u:g,p};
        for(int i=0;i<4;i++){
            auto&v=all[i];auto mid=v.begin()+1+be64toh(v[0].left);
            auto lt=[](Pair a,Pair b){return be64toh(a.left)<be64toh(b.left);};
            sort(v.begin()+1,mid,lt);sort(mid,v.end(),lt);
            size_t n=v.size()*16;
            vector<char> compressed(ZSTD_compressBound(n)),copy(n);
            size_t len=ZSTD_compress(compressed.data(),compressed.size(),v.data(),n,3);
            assert(!ZSTD_isError(len));
            assert(ZSTD_decompress(copy.data(),n,compressed.data(),len)==n&&!memcmp(copy.data(),v.data(),n));
            sums.raw[i]+=n;sums.zip[i]+=len;replies[i].push_back(move(v));
        }
    }
    for(auto&v:replies)assert(reconstruct(v).counts==check);
    return sums;
}
V synthetic(int M,int len,int group,int diversity,int seed){
    // Equal trace lengths, grouped round-robin interleaving.
    // A percentage of traces get private endpoint labels, others share label 0.
    mt19937 gen(seed);vector<int> rare(M);
    for(int i=0;i<M;i++){unsigned x=gen();rare[i]=diversity>0&&x%100<unsigned(diversity);}
    V a;a.reserve(M*len);
    for(int b=0;b<M;b+=group)for(int j=0;j<len;j++)for(int i=b;i<min(M,b+group);i++){
        int label=(j==0||j==len-1)?(rare[i]?i+1:0):M+1+((i*13+j*7)%8);
        a.push_back({i,label,(int64_t)a.size()});
    }
    return a;
}
void evaluate(const V& a,string name,int k,int slack,bool detail,const Counts* oracleData=nullptr){
    int n=a.size(),l=(100-slack)*n/(100*k),u=((100+slack)*n+100*k-1)/(100*k);
    auto ends=edgeonly::endpoints(a);IX z(n,ends);auto inc=increments(a,ends.size());
    auto P=optimize(z,inc,k,l,u,true),W=optimize(z,inc,k,l,u,false);
    bool eq=equal_cost(z,P.cut);
    int sign=-1;auto j=joint::solve(z,inc,k,l,u,sign);
    assert(j.bytes==P.bytes&&j.cut==P.cut&&sign==(W.bytes>P.bytes));
    auto [all,any]=edgeonly::decide(z,k,l,u,1);
    assert((!eq||!sign)&&(!all||sign)&&(any||!sign));
    int path=all?1:!any?0:-1;
    int broken=0;set<int>x,y;
    for(auto e:ends){
        auto it=lower_bound(P.cut.begin(),P.cut.end(),e.f);
        broken+=e.j>*it;x.insert(e.x);y.insert(e.y);
    }
    cout<<name<<','<<n<<','<<ends.size()<<','<<k<<','<<slack<<','<<x.size()<<','<<y.size()<<','<<broken<<','<<W.bytes<<','<<P.bytes<<','<<eq<<','<<path<<','<<(!eq&&path==-1)<<','<<sign;
    if(!detail){cout<<'\n';return;}
    vector<int> lens(ends.size());for(auto e:a)++lens[e.id];
    auto pu=separate(z,inc,k,l,u,0),pg=separate(z,inc,k,l,u,1),pw=separate(z,inc,k,l,u,2);
    assert(W.bytes==pw.bytes&&pu.bytes>=W.bytes&&pg.bytes>=W.bytes);
    cout<<','<<pu.bytes<<','<<pg.bytes;
    vector<int> even;for(int i=0;i<=k;i++)even.push_back(i*n/k);
    const Counts& ref=*oracleData;
    int h=0;
    for(auto* cuts:{&even,&pu.cut,&pg.cut,&pw.cut,&P.cut}){
        Totals s=pack(a,lens,*cuts,ref);
        for(int i=0;i<4;i++)assert(s.raw[i]>=Quad({pu.bytes,pg.bytes,W.bytes,P.bytes})[i]);
        if(h)assert(s.raw[h-1]==Quad({pu.bytes,pg.bytes,W.bytes,P.bytes})[h-1]);
        if(h==4)assert((s.raw[2]==s.raw[3])==eq&&broken==s.split);
        ++h;
        for(auto v:s.raw)cout<<','<<v;
        for(auto v:s.zip)cout<<','<<v;
    }
    vector<grids::Event> ev;for(auto e:a)ev.push_back({e.id,e.label,e.time});
    grids::Envelope envelope(ev);
    for(int b:{1,4,16,64}){
        grids::NetRange r(envelope.box(k,l,u,b));
        assert((!r.peaklo||sign)&&(r.peakhi||!sign));
        cout<<','<<(r.peaklo?1:!r.peakhi?0:-1);
    }
    cout<<'\n';
}
int main(int argc,char**argv){
    assert(argc>=2);string mode=argv[1];
    if(mode=="synthetic"){
        for(int seed:{1103,2221,4441})for(int len:{1,4,16})for(int group:{1,32,256,1024})for(int pct:{0,5,25,100}){
            auto a=synthetic(1024,len,group,pct,seed);
            string name="S_"+to_string(seed)+"_"+to_string(len)+"_"+to_string(group)+"_"+to_string(pct);
            for(int k:{2,4,8,10,16})for(int slack:{5,10,20})evaluate(a,name,k,slack,false);
        }
    }else if(mode=="large"){
        for(int group:{1,100000}){
            auto a=synthetic(100000,100,group,5,1103);
            evaluate(a,"N10M_"+to_string(group),10,10,false);
        }
    }else{
        assert(argc==5);
        auto a=binary(argv[2]);string name=argv[3];
        if(mode=="detail"){
            auto ref=oracle(argv[4]);
            for(int k:{8,10})evaluate(a,name,k,10,true,&ref);
        }else{
            assert(mode=="matrix");
            for(int k:{2,4,8,10,16})for(int slack:{5,10,20})evaluate(a,name,k,slack,false);
        }
    }
}
