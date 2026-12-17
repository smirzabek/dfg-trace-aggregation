"""Exploratory sensitivity: within each trace reverse only groups of simultaneous events."""
from collections import Counter
from pathlib import Path
from itertools import groupby
import csv,struct
from prep import save
def variants(root,tags):
    alt=root/'ties';(alt/'input').mkdir(parents=True,exist_ok=True);(alt/'results').mkdir(exist_ok=True)
    diff=[]
    for tag in tags:
        if tag in {'b17','b19','rtf'}:continue
        buf=(root/'input'/f'{tag}_CASE.bin').read_bytes()
        events=list(struct.iter_unpack('<qqq',buf))
        rev=[];changed=set();tied=0
        # CASE is in XES trace order and nondecreasing time order per trace.
        for (i,t),g in groupby(events,key=lambda a:(a[0],a[2])):
            group=list(g)
            if len(group)>1:
                tied+=1
                if group[::-1]!=group:changed.add(i)
            rev+=group[::-1]
        shifts=sum(x!=y for x,y in zip(rev,events))
        assert len(rev)==len(events)
        def counts(a):
            F,S,T=Counter(),Counter(),Counter()
            for i,v in groupby(a,key=lambda r:r[0]):
                acts=[z[1] for z in v]
                F.update(zip(acts,acts[1:]));S[acts[0]]+=1;T[acts[-1]]+=1
            return F,S,T
        x=counts(events);F,S,T=counts(rev)
        # The alternate receiver is checked against the direct sequence, not against original SQL.
        with (alt/'results'/f'{tag}_sql.csv').open('w',newline='') as f:
            w=csv.writer(f);w.writerow(['type','a','b','count'])
            for (a,b),v in sorted(F.items()):w.writerow(('F',a,b,v))
            for a,v in sorted(S.items()):w.writerow(('S',a,-1,v))
            for a,v in sorted(T.items()):w.writerow(('T',a,-1,v))
        diff.append(dict(log=tag,simultaneous_groups=tied,traces_changed=len(changed),positions_changed=shifts,F_changed=int(F!=x[0]),S_changed=int(S!=x[1]),T_changed=int(T!=x[2])))
        for order in ('CASE','TIME'):
            if order=='TIME':rev.sort(key=lambda a:a[2])
            original=(root/'input'/f'{tag}_{order}.bin').read_bytes()
            assert all((c,t)==(i,u) for (c,_,t),(i,_,u) in zip(rev,struct.iter_unpack('<qqq',original)))
            with (alt/'input'/f'{tag}_{order}.bin').open('wb') as f:
                for v in rev:f.write(struct.pack('<qqq',*v))
    save(root/'results'/'ties_input.csv',diff)
    return alt
if __name__=='__main__':
    from prep import catalog
    variants(Path('trial'),list(catalog))

