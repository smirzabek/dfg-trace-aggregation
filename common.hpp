#include <bits/stdc++.h>
#include "base/v13/index.hpp"
#ifdef NDEBUG
#error This experiment requires assertions.
#endif
using namespace std;
namespace edgeonly{
#define TEST_ONLY
#include "base/v13/limits.cpp"
}
#include "base/pipeline/io.hpp"
#include "base/pipeline/plan.hpp"
#include "base/pipeline/wire.hpp"
using Clock=chrono::steady_clock;
using Dur=long long;
Dur elapsed(Clock::time_point a,Clock::time_point b){return chrono::duration_cast<chrono::nanoseconds>(b-a).count();}
Counts oracle(string csv){
    ifstream in(csv);assert(in);string s;getline(in,s);Counts f;
    while(getline(in,s)){
        replace(s.begin(),s.end(),',',' ');istringstream row(s);
        char c;int a,b;U v;row>>c>>a>>b>>v;assert(row);
        f[c=='F'?key(a,b):c=='S'?key(START,a):key(a,END)]+=v;
    }
    return f;
}
#include "decision.hpp"
