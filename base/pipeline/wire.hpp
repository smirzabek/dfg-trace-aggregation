// TCP loopback on one Linux host. Input framing is an 8-byte length followed
// by 16 bytes per event. Reply matches the paper's big-endian record format.
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
using U=uint64_t;using I=uint32_t;
using Counts=unordered_map<U,U>;
const I START=UINT32_MAX,END=START-1;
U key(I x,I y){return (U(x)<<32)|y;}
struct Data{U id;I label,length;};
struct Pair{U left,right;};
static_assert(sizeof(Data)==16&&sizeof(Pair)==16);
using Packet=vector<Pair>;
struct Tr {I first,last,n;bool agg=false;int u=-1;};
struct Components{
    vector<int> p,count;
    int add(){int i=p.size();p.push_back(-1);count.push_back(0);return i;}
    int root(int x){while(p[x]>=0)x=p[x];return x;}
    void link(int x,int y){
        x=root(x);y=root(y);
        if(x!=y){
            if(p[x]>p[y])swap(x,y);
            count[x]+=count[y];p[x]+=p[y];p[y]=x;
        }
        ++count[x];
    }
};
Packet encode(const vector<Data>& data){
    unordered_map<U,Tr> traces;
    Counts f;
    // Store each trace's global length in the independent input stream.
    unordered_map<U,I> total;
    for(auto r:data){
        U c=be64toh(r.id);I v=ntohl(r.label);
        auto [it,newtrace]=traces.try_emplace(c,Tr{v,v,1});
        if(newtrace)total[c]=ntohl(r.length);
        else{
            auto &z=it->second;++f[key(z.last,v)];z.last=v;++z.n;
        }
    }
    Components g;unordered_map<U,int> id;
    auto vertex=[&](U k){
        auto [i,ins]=id.try_emplace(k,-1);if(ins)i->second=g.add();return i->second;
    };
    for(auto &[c,t]:traces)if(t.n==total.at(c)){
        t.u=vertex(2ULL*t.first);g.link(t.u,vertex(2ULL*t.last+1));
    }
    Packet out(1);
    for(auto &[c,t]:traces){
        if(t.u!=-1){int i=g.root(t.u);t.agg=g.count[i]>-g.p[i];}
        if(t.agg){++f[key(START,t.first)];++f[key(t.last,END)];}
        else out.push_back({htobe64(c),htobe64(key(t.first,t.last))});
    }
    out[0]={htobe64(out.size()-1),htobe64(f.size())};
    for(auto [k,n]:f)out.push_back({htobe64(k),htobe64(n)});
    return out;
}
void tx(int fd,const void *p,size_t n){
    for(auto a=(const char*)p;n;){
        ssize_t z=send(fd,a,n,MSG_NOSIGNAL);if(z<0&&errno==EINTR)continue;
        assert(z>0);n-=z;a+=z;
    }
}
void rx(int fd,void*p,size_t n){
    for(auto a=(char*)p;n;){
        ssize_t z=recv(fd,a,n,0);if(z<0&&errno==EINTR)continue;
        assert(z>0);n-=z;a+=z;
    }
}
void worker(int fd){
    U n;rx(fd,&n,8);n=be64toh(n);assert(n>0&&n<=2000000);
    vector<Data> d(n);rx(fd,d.data(),n*16);
    Packet out=encode(d);tx(fd,out.data(),16*out.size());close(fd);
}
struct Output{Counts counts;long long reply=0;};
Output reconstruct(const vector<Packet>& packets){
    Output out;auto &f=out.counts;
    unordered_map<U,I> prior;
    for(auto &a:packets){
        out.reply+=16*a.size();
        size_t n=be64toh(a[0].left);assert(1+n+be64toh(a[0].right)==a.size());
        for(size_t j=1;j<=n;j++){
            U c=be64toh(a[j].left),v=be64toh(a[j].right);I x=v>>32,y=I(v);
            auto [it,first]=prior.try_emplace(c,y);
            ++f[key(first?START:it->second,x)];it->second=y;
        }
        for(size_t j=n+1;j<a.size();j++)f[be64toh(a[j].left)]+=be64toh(a[j].right);
    }
    for(auto [c,v]:prior)++f[key(v,END)];
    return out;
}
vector<Packet> execute(const V& a,const vector<int>& sizes,const vector<int>& cuts){
    int K=int(cuts.size())-1;
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    socklen_t bytes=sizeof(addr);
    int s=socket(AF_INET,SOCK_STREAM,0);assert(s>=0);
    int rc=bind(s,(sockaddr*)&addr,bytes);assert(rc==0);
    rc=getsockname(s,(sockaddr*)&addr,&bytes);assert(rc==0);rc=listen(s,K);assert(rc==0);
    vector<int> fd(K);vector<thread> tasks;int yes=1;
    for(int i=0;i<K;i++){
        fd[i]=socket(AF_INET,SOCK_STREAM,0);assert(fd[i]>=0);
        setsockopt(fd[i],IPPROTO_TCP,TCP_NODELAY,&yes,sizeof(yes));
        rc=connect(fd[i],(sockaddr*)&addr,bytes);assert(rc==0);
        int peer=accept(s,nullptr,nullptr);assert(peer>=0);
        tasks.emplace_back(worker,peer);
    }
    close(s);
    vector<Data> b;
    for(int i=0;i<K;i++){
        b.clear();
        for(int j=cuts[i];j<cuts[i+1];j++){
            auto r=a[j];b.push_back({htobe64(r.id),htonl(r.label),htonl(sizes[r.id])});
        }
        U n=htobe64(b.size());tx(fd[i],&n,8);tx(fd[i],b.data(),b.size()*16);
    }
    vector<Packet> packets(K);
    for(int i=0;i<K;i++){
        Pair h;rx(fd[i],&h,16);
        auto n=be64toh(h.left)+be64toh(h.right);assert(n<=4*a.size());
        auto& pkt=packets[i];pkt.resize(n+1);pkt[0]=h;
        rx(fd[i],pkt.data()+1,n*16);close(fd[i]);
    }
    for(auto &w:tasks)w.join();
    return packets;
}
