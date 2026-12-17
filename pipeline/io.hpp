// Read the 19 identified XES logs only. Reject DTDs. Raw table stores the
// original trace and event order. An SQL oracle checks the ordered triples.
#include <expat.h>
#include <zlib.h>
#include <openssl/sha.h>
using Row=edgeonly::Event;
using V=vector<Row>;
string digest(const V& a){
    unsigned char hash[32]; SHA256((const unsigned char*)a.data(),a.size()*sizeof(Row),hash);
    ostringstream s;
    for(auto v:hash)s<<hex<<setw(2)<<setfill('0')<<int(v);
    return s.str();
}
long long stamp(const char* t){
    auto num=[&](int i){return (t[i]-'0')*10+t[i+1]-'0';};
    assert(strlen(t)>=20&&t[4]=='-'&&t[7]=='-'&&t[10]=='T');
    tm v{};v.tm_year=num(0)*100+num(2)-1900;v.tm_mon=num(5)-1;v.tm_mday=num(8);
    v.tm_hour=num(11);v.tm_min=num(14);v.tm_sec=num(17);
    int i=19,f=0,d=100000;
    if(t[i]=='.'){for(++i;isdigit(t[i]);++i){f+=d*(t[i]-'0');d/=10;}}
    assert(t[i]=='Z'||t[i]=='+'||t[i]=='-');
    int off=t[i]=='Z'?0:(t[i]=='+'?1:-1)*(num(i+1)*60+num(i+4));
    return (timegm(&v)-60LL*off)*1000000LL+f;
}
struct Reader{
    V a;
    unordered_map<string,int> labs;
    int trace=-1,depth=0,ev=-1,lab=-1;
    long long ts=LLONG_MIN;
    static void begin(void* ctx,const char* name,const char** at){
        auto &s=*(Reader*)ctx;++s.depth;
        if(!strcmp(name,"trace")){++s.trace;return;}
        if(!strcmp(name,"event")){s.ev=s.depth;s.lab=-1;s.ts=LLONG_MIN;return;}
        if(s.ev<0||s.depth!=s.ev+1)return;
        const char *k=nullptr,*v=nullptr;
        for(int i=0;at[i];i+=2){
            if(!strcmp(at[i],"key"))k=at[i+1];
            if(!strcmp(at[i],"value"))v=at[i+1];
        }
        if(!k||!v)return;
        if(!strcmp(k,"concept:name"))s.lab=s.labs.try_emplace(v,s.labs.size()).first->second;
        if(!strcmp(k,"time:timestamp"))s.ts=stamp(v);
    }
    static void end(void*ctx,const char* name){
        auto &s=*(Reader*)ctx;
        if(!strcmp(name,"event")){
            assert(s.trace>=0&&s.lab>=0&&s.ts!=LLONG_MIN);
            s.a.push_back({s.trace,s.lab,s.ts});s.ev=-1;
        }
        --s.depth;
    }
    V read(const string& file){
        gzFile f=gzopen(file.c_str(),"rb");assert(f);
        XML_Parser p=XML_ParserCreate(nullptr);assert(p);
        XML_SetUserData(p,this);XML_SetElementHandler(p,begin,end);
        XML_SetStartDoctypeDeclHandler(p,[](void*,const char*,const char*,const char*,int){abort();});
        vector<char> buf(1<<17);
        for(;;){
            int n=gzread(f,buf.data(),buf.size());assert(n>=0);
            if(XML_Parse(p,buf.data(),n,n==0)==XML_STATUS_ERROR)abort();
            if(!n)break;
        }
        XML_ParserFree(p);int rc=gzclose(f);assert(!rc);
        return move(a);
    }
};
V binary(const string& file){
    ifstream f(file,ios::binary|ios::ate);assert(f&&f.tellg()>0&&f.tellg()%24==0);
    V a(size_t(f.tellg())/24);f.seekg(0);f.read((char*)a.data(),24*a.size());assert(f);return a;
}
vector<int> order_rows(V& a,bool time_order){
    auto lt=[](const Row&x,const Row&y){return x.time<y.time;};
    vector<int> lengths;
    for(size_t i=0,j;i<a.size();i=j){
        assert(a[i].id==(long long)lengths.size());
        j=i+1;while(j<a.size()&&a[j].id==a[i].id)++j;
        if(j-i>1)stable_sort(a.begin()+i,a.begin()+j,lt);
        lengths.push_back(j-i);
    }
    if(time_order)stable_sort(a.begin(),a.end(),lt);
    return lengths;
}
