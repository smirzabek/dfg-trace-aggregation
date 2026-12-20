#include "common.hpp"
// Small public SQLite C ABI subset for Linux images shipping the runtime .so only.
#if __has_include(<sqlite3.h>)
#include <sqlite3.h>
#else
extern "C" {
struct sqlite3;struct sqlite3_stmt;
int sqlite3_open(const char*,sqlite3**);int sqlite3_close(sqlite3*);
int sqlite3_exec(sqlite3*,const char*,int(*)(void*,int,char**,char**),void*,char**);
int sqlite3_prepare_v2(sqlite3*,const char*,int,sqlite3_stmt**,const char**);
int sqlite3_bind_int64(sqlite3_stmt*,int,long long);
int sqlite3_step(sqlite3_stmt*);int sqlite3_reset(sqlite3_stmt*);int sqlite3_finalize(sqlite3_stmt*);
long long sqlite3_column_int64(sqlite3_stmt*,int);const char*sqlite3_libversion();
}
const int SQLITE_DONE=101,SQLITE_ROW=100;
#endif
const char*query=R"sql(
WITH lagged AS MATERIALIZED (
 SELECT lag(a) OVER w AS prev, a, lead(a) OVER w AS nxt
 FROM e WINDOW w AS (PARTITION BY c ORDER BY stamp,pos))
SELECT prev,a,COUNT(*) FROM lagged WHERE prev IS NOT NULL GROUP BY prev,a
UNION ALL SELECT 4294967295,a,COUNT(*) FROM lagged WHERE prev IS NULL GROUP BY a
UNION ALL SELECT a,4294967294,COUNT(*) FROM lagged WHERE nxt IS NULL GROUP BY a
)sql";
int main(int argc,char**argv){
    assert(argc==4);
    auto ref=oracle(argv[3]);
    for(int i=0;i<=9;i++){
        auto s=Clock::now();auto a=binary(argv[1]);auto t=Clock::now();
        sqlite3*db=nullptr;assert(sqlite3_open(":memory:",&db)==0);
        auto exec=[&](const char*x){assert(sqlite3_exec(db,x,nullptr,nullptr,nullptr)==0);};
        exec("PRAGMA temp_store=MEMORY;CREATE TABLE e(pos INTEGER PRIMARY KEY,c INTEGER,a INTEGER,stamp INTEGER);BEGIN");
        sqlite3_stmt*q=nullptr;
        auto prep=[&](const char*x){assert(sqlite3_prepare_v2(db,x,-1,&q,nullptr)==0);};
        prep("INSERT INTO e(c,a,stamp) VALUES(?,?,?)");
        for(auto r:a){
            assert(!sqlite3_bind_int64(q,1,r.id)&&!sqlite3_bind_int64(q,2,r.label)&&!sqlite3_bind_int64(q,3,r.time));
            assert(sqlite3_step(q)==SQLITE_DONE&&!sqlite3_reset(q));
        }
        assert(!sqlite3_finalize(q));exec("COMMIT");auto u=Clock::now();
        exec("CREATE INDEX ix ON e(c,stamp,pos,a)");auto v=Clock::now();
        prep(query);int rc;Counts ret;
        while((rc=sqlite3_step(q))==SQLITE_ROW)
            ret[key(sqlite3_column_int64(q,0),sqlite3_column_int64(q,1))]=sqlite3_column_int64(q,2);
        assert(rc==SQLITE_DONE&&!sqlite3_finalize(q));auto w=Clock::now();
        assert(ret==ref);assert(!sqlite3_close(db));
        if(i)cout<<argv[2]<<','<<sqlite3_libversion()<<','<<i<<','<<a.size()<<','<<elapsed(s,t)<<','<<elapsed(t,u)<<','<<elapsed(u,v)<<','<<elapsed(v,w)<<','<<elapsed(s,w)<<",1\n";
    }
}
