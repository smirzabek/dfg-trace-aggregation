#pragma once
// Insertion-only maximum-weight bicircular basis.
// 1..v are vertices; edge f is a node v+f storing weight f.
// The public update returns the unique rejected weight, including self-rejection.
#include <vector>
#include <algorithm>
#include <cassert>
#include <limits>
struct DynamicBasis {
    static constexpr int inf=std::numeric_limits<int>::max();
    struct Node { int c[2]={0,0}, p=0, w=inf, mn=inf; bool rev=false; };
    int v;
    std::vector<Node> t;
    std::vector<int> aux, extra, x,y;
    DynamicBasis(int vertices,int n):v(vertices),t(v+n+1),extra(v+n+1),x(n+1),y(n+1){}
    bool top(int i){
        int p=t[i].p;return !p||(t[p].c[0]!=i&&t[p].c[1]!=i);
    }
    void pull(int i){t[i].mn=std::min({t[i].w,t[t[i].c[0]].mn,t[t[i].c[1]].mn});}
    void reverse(int i){if(i){std::swap(t[i].c[0],t[i].c[1]);t[i].rev^=1;}}
    void push(int i){if(t[i].rev){reverse(t[i].c[0]);reverse(t[i].c[1]);t[i].rev=false;}}
    void rotate(int i){
        int p=t[i].p,r=t[p].p,d=(t[p].c[1]==i),b=t[i].c[d^1];
        if(!top(p))t[r].c[t[r].c[1]==p]=i;
        t[i].p=r;t[p].c[d]=b;if(b)t[b].p=p;t[i].c[d^1]=p;t[p].p=i;
        pull(p);pull(i);
    }
    void splay(int i){
        aux.clear();int k=i;aux.push_back(k);
        while(!top(k)){k=t[k].p;aux.push_back(k);}
        for(auto it=aux.rbegin();it!=aux.rend();++it)push(*it);
        while(!top(i)){
            int p=t[i].p,r=t[p].p;
            if(!top(p))rotate(((t[r].c[1]==p)==(t[p].c[1]==i))?p:i);
            rotate(i);
        }
    }
    void access(int i){
        int last=0;
        for(int a=i;a;a=t[a].p){ splay(a);t[a].c[1]=last;pull(a);last=a; }
        splay(i);
    }
    void reroot(int a){access(a); reverse(a);}
    int root(int i){
        access(i);push(i);while(t[i].c[0]){i=t[i].c[0];push(i);}splay(i);return i;
    }
    void link(int a,int b){reroot(a);t[a].p=b;}
    void cut(int a,int b){
        reroot(a);access(b);assert(t[b].c[0]==a&&!t[a].c[1]);
        t[b].c[0]=0;t[a].p=0;pull(b);
    }
    // Queries restore the root to preserve the component-to-chord mapping.
    int path(int a,int b){
        if(a==b)return inf;
        int base=root(a);reroot(a);access(b);int w=t[b].mn;reroot(base);
        return w;
    }
    int tail_cycle(int u,int chord){
        assert(chord);
        return std::min({chord,path(u,x[chord]),path(u,y[chord])});
    }
    void tree_edge(int f){link(x[f],v+f);link(v+f,y[f]);}
    void add_independent(int f){
        int a=root(x[f]),b=root(y[f]);
        if(a==b){assert(!extra[a]);extra[a]=f;return;}
        assert(!extra[a]||!extra[b]);
        int q=std::max(extra[a],extra[b]);extra[a]=extra[b]=0;
        tree_edge(f);extra[root(x[f])]=q;
    }
    void erase(int f){
        int r=root(x[f]),q=extra[r];extra[r]=0;assert(q);
        if(f==q)return;
        cut(x[f],v+f);cut(y[f],v+f);
        if(root(x[q])!=root(y[q]))tree_edge(q);
        else extra[root(x[q])]=q;
    }
    int insert(int f,int a,int b){
        assert(f>0&&a>0&&b>0&&a!=b&&!x[f]);
        x[f]=a;y[f]=b;t[v+f].w=t[v+f].mn=f;
        int i=extra[root(a)],j=extra[root(b)],h=0;
        if(i&&j){
            h=std::min({f,tail_cycle(a,i),tail_cycle(b,j)});
            if(h==f)return h;
            erase(h);
        }
        add_independent(f);return h;
    }
};
