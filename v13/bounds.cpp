#define NO_MAIN
#include "engine.cpp"
#include "bounds.hpp"
int main(int argc,char**argv){
    assert(argc==3);string root=argv[1],nm=argv[2];
    auto A=getdata(root,nm);
    Envelope e(A);
    ofstream out(root+"/results/"+nm+"_bounds.csv"),cells(root+"/results/"+nm+"_cells.csv");
    cells<<"name,K,stage,a,b,p,q,min_traces,max_traces,min_surplus,max_surplus,core_trees,forced_trees,matching,min_gain_records,max_gain_records\n";
    out<<"name,K,grid,stage,low_records,high_records\n";
    for(int k:{8,10}){
        Params s(e.n,k);
        vector<pair<int,int>> prev;
        for(int g:{1,4,16}){
            auto z=e.box(k,s.l,s.u,g,&cells,nm);
            for(int i=0;i<k;i++){
                if(!prev.empty())assert(z[i].first>=prev[i].first&&z[i].second<=prev[i].second);
                out<<nm<<","<<k<<","<<g<<","<<i+1<<","<<z[i].first<<","<<z[i].second<<"\n";
            }
            prev=z;
        }
    }
}

