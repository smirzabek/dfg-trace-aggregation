"""Independent exact prices without using a graph algorithm or segment tree."""
from itertools import product
from collections import Counter
from pathlib import Path
from prep import save
def create(s):
    letters=iter(s)
    return [(0,next(letters)) if j in (1,2,3,4,6,7) else (j,'A' if j<10 else 'B') for j in range(1,11)]
def traces(log):
    r={}
    for i,(t,a) in enumerate(log,1):r.setdefault(t,[]).append((i,a))
    return r
def signature(log):
    r=traces(log)
    return ([c for c,a in log],{k:(v[0],v[-1],Counter((a,b) for (_,a),(_,b) in zip(v,v[1:]))) for k,v in r.items()})
def one(log,t,j):
    g=traces(log);r=traces(log[t:j])
    pairs={(x[1],y[1])for v in r.values()for x,y in zip(v,v[1:])}
    full=[id for id in r if len(r[id])==len(g[id])]
    def records(marked):
        s={r[x][0][1]for x in marked};z={r[x][-1][1]for x in marked}
        return len(r)+len(pairs)-len(marked)+len(s)+len(z)
    w=min(records([]),records(full))
    p=min(records([c for c,flag in zip(full,selection)if flag])for selection in product([0,1],repeat=len(full)))
    return 16*(1+w),16*(1+p),len(pairs)
def examples(out):
    logs=[create(t)for t in ('AABAAA','AAABAA')]
    assert signature(logs[0])==signature(logs[1])
    rows=[]
    for name,log in zip(('X','Y'),logs):
        for cut in (4,5,6):
            w1,p1,q1=one(log,0,cut);w2,p2,q2=one(log,cut,10)
            rows.append(dict(log=name,cut=cut,Q1=q1,Q2=q2,W1=w1,W2=w2,P1=p1,P2=p2,C0=w1+w2,C1=min(w1+p2,w2+p1),C2=p1+p2))
    costs=[tuple(min(v[k]for v in rows if v['log']==s)for k in ('C0','C1','C2'))for s in ('X','Y')]
    assert costs==[(176,176,176),(176,160,160)]
    save(out/'counterexample.csv',rows)
    z=list(enumerate('AAABAAABBB'))
    options=[]
    for a,b,c in product(range(1,5),repeat=3):
        if a+b+c!=10:continue
        cuts=(0,a,a+b,10);ds=[]
        for t,j in zip(cuts,cuts[1:]):
            w,p,_=one(z,t,j);ds.append((w-p)//16)
        options.append(dict(lengths=f'{a} {b} {c}',d1=ds[0],d2=ds[1],d3=ds[2],peak=max(ds)))
    assert len(options)==6 and {r['peak'] for r in options}=={1}
    assert all(min(v[k]for v in options)==0 for k in ('d1','d2','d3'))
    save(out/'minimax.csv',options)
if __name__=='__main__':examples(Path(__file__).resolve().parent)
