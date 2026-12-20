"""Independent tiny examples. Each letter is a distinct, single-event trace."""
from collections import Counter
from itertools import product
from fractions import Fraction
def block(s):
    u=len(s);g=2*len(set(s));p=sum(min(2,x) for x in Counter(s).values())
    return 16*(1+min(u,g)),16*(1+p)
def profile(s,l,u):
    cases=[]
    for k in range(max(l,len(s)-u),min(u,len(s)-l)+1):
        w,p=block(s[:k]);v,q=block(s[k:])
        cases.append((k,w+v,min(w+q,v+p),p+q))
    A,C1,C2=(min(c[i] for c in cases) for i in (1,2,3))
    return cases,(A,C1,C2),max(Fraction(A-C1),Fraction(A-C2,2))
if __name__=='__main__':
    d=profile('ABAACCAC',3,5)
    assert d[1:]==((144,144,128),8)
    print('ABAACCAC',d)
    for n in range(5,11):
        for a in product('ABC',repeat=n):
            s=''.join(a);cases,(w,c,p),h=profile(s,2,n-2)
            if w==p and next(v for k,v,_,m in cases if m==p)>p:
                print('tie example',s,cases,(w,c,p),h);quit()
    raise RuntimeError
