"""Read only XES trace id, activity and timestamp. Byte-level integrity before parsing."""
import csv, gzip, hashlib, json, sqlite3, struct, sys, urllib.request,io,concurrent.futures as cf
import xml.etree.ElementTree as ET
from collections import Counter
from datetime import datetime,timezone
from pathlib import Path
src=Path(__file__).resolve().parent
catalog=json.loads((src/'catalog.json').read_text())
def save(path,items):
    with open(path,'w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,items[0].keys()); w.writeheader(); w.writerows(items)
def checksum(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def only(e,key):
    v,=[x.attrib['value'] for x in e if x.get('key')==key]
    assert v
    return v
def parse(inputs):
    tag,file,work=inputs
    verify=catalog[tag]
    assert checksum(file)==verify['sha256'],tag
    epoch=datetime(1970,1,1,tzinfo=timezone.utc)
    names={};keys=set();tot=ties=changed=0
    starts,ends,edges=Counter(),Counter(),Counter()
    pack=struct.Struct('<qqq').pack
    order=[];raw=[]
    with file.open('rb') as f:gz=f.read(2)==b'\x1f\x8b'
    with (gzip.open if gz else open)(file,'rb') as inputfile:
        tree=ET.iterparse(inputfile,events=('start','end'))
        _,top=next(tree)
        for what,tr in tree:
            if what!='end' or tr.tag.split('}')[-1]!='trace':continue
            key=only(tr,'concept:name')
            assert key not in keys,(tag,'duplicate identity')
            cid=len(keys);keys.add(key)
            stack=[]
            for e in tr.findall('{*}event'):
                name=only(e,'concept:name')
                ai=names.setdefault(name,len(names))
                stamp=datetime.fromisoformat(only(e,'time:timestamp').replace('Z','+00:00'))
                assert stamp.tzinfo
                dt=stamp-epoch
                t=dt.microseconds+10**6*(dt.seconds+86400*dt.days)
                stack.append((cid,ai,t))
            assert stack,(tag,'empty trace')
            tot+=len(stack)
            raw.extend(stack)
            new=sorted(stack,key=lambda v:v[2])
            changed+=int(new!=stack)
            ties+=int(any(x[2]==y[2] for x,y in zip(new,new[1:])))
            starts[new[0][1]]+=1; ends[new[-1][1]]+=1
            edges.update((x[1],y[1]) for x,y in zip(new,new[1:]))
            order.extend(new);top.remove(tr)
    assert tot==sum(edges.values())+len(keys)
    def binary(k):
        output=work/'input'/(tag+'_'+k+'.bin')
        with output.open('wb') as f:
            for it in order:f.write(pack(*it))
        return checksum(output)
    hcase=binary('CASE')
    order.sort(key=lambda v:v[2])
    htime=binary('TIME')
    del order
    if tag in ('b17','b19','rtf'):
        d={v:k for k,v in (row.split() for row in (src/'original_hashes.txt').read_text().splitlines())}
        assert (hcase,htime)==tuple(d[tag+'_'+a+'.bin'] for a in ('CASE','TIME'))
    con=sqlite3.connect(':memory:')
    con.execute('create table events(pos integer primary key,c integer,a integer,stamp integer)')
    con.executemany('insert into events values(?,?,?,?)', ((j,c,a,t) for j,(c,a,t) in enumerate(raw,1)))
    F,S,T=Counter(),Counter(),Counter()
    for p,a,b,v in con.execute((src/'oracle.sql').read_text()):
        if p is None:S[a]+=v
        else:F[p,a]+=v
        if b is None:T[a]+=v
    con.close()
    assert (F,S,T)==(edges,starts,ends)
    with (work/'results'/(tag+'_sql.csv')).open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['type','a','b','count'])
        for (a,b),v in sorted(F.items()):w.writerow(('F',a,b,v))
        for a,v in sorted(S.items()):w.writerow(('S',a,-1,v))
        for a,v in sorted(T.items()):w.writerow(('T',a,-1,v))
    print(tag,tot,len(keys),len(names),'SQL ok',flush=True)
    return dict(log=tag,N=tot,M=len(keys),sigma=len(names),Q=len(F),s=len(S),z=len(T),traces_with_ties=ties,reordered=changed,sha_CASE=hcase,sha_TIME=htime)
def prep(tags,raw,work,download=False,workers=2):
    jobs=[]
    for tag in tags:
        p=raw/(tag+'.xes')
        if download and not p.exists():
            with urllib.request.urlopen(catalog[tag]['url'],timeout=200) as f:data=f.read()
            assert hashlib.sha256(data).hexdigest()==catalog[tag]['sha256']
            p.write_bytes(data)
        jobs.append((tag,p,work))
    with cf.ProcessPoolExecutor(workers) as pool:
        results=list(pool.map(parse,jobs))
    save(work/'results'/'datasets.csv',results)
if __name__=='__main__':
    prep([k for k in catalog if catalog[k]['group']=='new'],Path('raw'),Path('trial'),workers=4)

