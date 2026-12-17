"""All binary aggregation choices, including two block counterexamples."""
from packets import check,reference,save,HERE
from itertools import combinations,product
from collections import Counter
def subsets(L):
    for k in range(len(L)+1):yield from combinations(L,k)
def gain(chars):
    # All traces have a single event. Each selected label costs two records.
    return min(len(chars),2*len(set(chars)))-min(len(chars)-len(s)+2*len(set(s)) for s in subsets(chars))
def graph_gap():
    word="BBAAABB";data=[]
    for t in range(1,7):
        x,y=word[:t],word[t:]
        data.append(dict(t=t,left=x,right=y,delta1=gain(x),delta2=gain(y)))
    assert not any(r["delta1"] or r["delta2"] for r in data)
    best=max(gain((word[0],)+chosen) for chosen in subsets(word[1:6]))
    assert best==gain("BAAA")==1
    return data
def twins():
    results=[];sigs=[]
    for name,path in [("X","AABAAA"),("Y","AAABAA")]:
        x=iter(path)
        a=[(c,ord(next(x) if c==1 else ("B" if c==5 else "A")))for c in [1,1,1,1,2,1,1,3,4,5]]
        totals,ref=reference(a)
        by_trace=[[(i,v)for i,(c,v) in enumerate(a)if c==tag]for tag in range(1,6)]
        sigs.append(([c for c,v in a],[(u[0],u[-1],Counter((b,d)for (_,b),(_,d) in zip(u,u[1:]))) for u in by_trace]))
        for cut in (4,5,6):
            W=check(a,[0,cut,10],False,totals,ref)[0]
            P=check(a,[0,cut,10],True,totals,ref)[0]
            results.append(dict(log=name,cut=cut,W=W,P=P))
    assert sigs[0]==sigs[1]
    assert [(r["W"],r["P"])for r in results]==[(192,176),(192,192),(176,176),(176,160),(176,176),(176,176)]
    return results
if __name__=="__main__":
    import sys
    from pathlib import Path
    assert __debug__
    output=Path(sys.argv[1]);output.mkdir(exist_ok=True,parents=True)
    save(output/"graph_gap.csv",graph_gap());save(output/"twins_encoded.csv",twins())
    from examples import one
    word=list(enumerate("ABAACCAC"));vals=[]
    for t in (3,4,5):
        w,p,_=one(word,0,t)
        w2,p2,_=one(word,t,8)
        vals.append([w+w2,min(p+w2,w+p2),p+p2])
    assert vals==[[144,144,144],[160,144,128],[160,144,144]]
    print("16c gap and 17d twins verified")

