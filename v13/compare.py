"""Exact comparison using integer bytes and rational breakpoints."""
import csv
from collections import defaultdict,Counter
from fractions import Fraction
from pathlib import Path
from prep import save
base=Path(__file__).resolve().parent
def rows(file):
    with Path(file).open(encoding='utf8') as f:return list(csv.DictReader(f))
def getkey(row):return row['log']+'_'+row['order'],row['K'],row['H1']
def planmap(r):
    d=defaultdict(dict)
    for row in r:
        k=(row['name'],row['K'],row['H1'])
        q=int(row['q']);assert q not in d[k]
        d[k][q]=int(row['bytes'])
    return d
def breakpoint(w,K):
    assert set(w)==set(range(-1,K+1)) and all(w[i]>=w[i+1] for i in range(K))
    return max(Fraction(w[0]-w[q],q)for q in range(1,K+1))
def compare(out):
    d=planmap(rows(base/'plans.csv'))
    g={(r['name'],r['K']):r for r in rows(base/'runs.csv')}
    alt={(r['name'],r['K']):r for r in rows(base/'runs2.csv')}
    rt={getkey(r):r for r in rows(base/'ties.csv')}
    b=defaultdict(list)
    for r in rows(base/'bounds.csv'):
        if r['grid']=='16':b[r['name'],r['K']].append((int(r['low_records']),int(r['high_records'])))
    def band(G,n,k):return tuple(16*int(G[n,k][q])for q in ['L','U'])
    agg=defaultdict(Counter);records=[]
    for row in rows(base/'real.csv'):
        key=getkey(row)
        n,k,bit=key;K=int(k);w=d[key]
        target=breakpoint(w,K)
        assert w[0]==int(row['W']) and w[K]==int(row['P']) and w[-1]==int(row['Bplus'])
        assert target==Fraction(int(row['h_num']),int(row['h_den']))
        lo,hi=band(g,n,k);assert len(b[n,k])==K
        assert (w[-1]==-1)==(hi==0)
        prelo,prehi=[16*max(x)for x in zip(*b[n,k])]
        assert (prelo,prehi)==(int(row['h_lo_16']),int(row['h_hi_16']))
        assert prelo<=lo<=target<=hi<=prehi
        def record(group,x,y,t):
            for fee in [0,8,16,32,48]:
                c=agg[group,bit,fee];c['n']+=1
                c['saved']+=t>fee
                c['yes' if x>fee else 'no' if y<=fee else 'open']+=1
                c['exact']+=x==y
                c['width']+=y-x
                assert (x<=fee or t>fee)and(y>fee or t<=fee)
        record(row['sample']+'_g16',prelo,prehi,target)
        record(row['sample']+'_path',lo,hi,target)
        rec=dict(name=n,K=k,H1=bit,sample=row['sample'],A=w[0],R=w[K],h_star=str(target),
                 g16_lo=prelo,g16_hi=prehi,path_lo=lo,path_hi=hi,exact=lo==hi,
                 g16_at0='yes' if prelo else 'no' if prehi==0 else 'open',
                 path_at0='yes' if lo else 'no' if hi==0 else 'open',saved=w[0]>w[K])
        if key in rt:
            z=rt[key];x,y=band(alt,n,k)
            t=Fraction(int(z['reversed_h_num']),int(z['reversed_h_den']))
            assert x<=t<=y and (y==0)==(int(z['reversed_Bplus'])==-1)
            assert (target>0)!=(t>0) if int(z['changed_sign']) else (target>0)==(t>0)
            record('reversed_path',x,y,t)
            rec.update(reversed_lo=x,reversed_hi=y,reversed_h=str(t))
        records.append(rec)
    assert len(records)==152 and len(g)==76 and len(rt)==128 and len(alt)==64
    save(out/'comparison.csv',records)
    result=[]
    for (group,bit,fee),c in sorted(agg.items()):
        result.append(dict(group=group,H1=bit,fee=fee,n=c['n'],yes=c['yes'],no=c['no'],undecided=c['open'],
                          observed_savings=c['saved'],wrong=0,exact_interval=c['exact'],total_width=c['width']))
    save(out/'summary.csv',result)
if __name__=='__main__':compare(base)
