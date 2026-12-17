"""Independent byte encoder, receiver and streaming reference for H0, h=0."""
import sys,struct,csv,argparse,hashlib,json
from collections import Counter,defaultdict
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE/"v13"))
from prep import save
from compare import rows
M=(1<<32)-1
START,END=M,M-1
header=struct.Struct(">QQ")
trace=struct.Struct(">QII")
count=struct.Struct(">IIQ")
def reference(a):
    first={};last={};edges=Counter();freq=Counter()
    for c,v in a:
        if c in last:edges[last[c],v]+=1
        else:first[c]=v
        last[c]=v;freq[c]+=1
    return freq,(edges,Counter(first.values()),Counter(last.values()))
def encode(a,totals,partial):
    group=defaultdict(list);F=Counter()
    for c,v in a:
        if group[c]:F[group[c][-1],v]+=1
        group[c].append(v)
    # Components of full traces joined by identical starts or identical ends.
    first=defaultdict(list);last=defaultdict(list);full=set()
    for c,seq in group.items():
        if len(seq)==totals[c]:
            first[seq[0]].append(c);last[seq[-1]].append(c);full.add(c)
    agg=set()
    if not partial:
        if len(full)>len(first)+len(last):agg=full
    else:
        remaining=full.copy()
        while remaining:
            stack=[remaining.pop()];cc=set(stack);starts=set();ends=set()
            while stack:
                s=group[stack.pop()];starts.add(s[0]);ends.add(s[-1])
                for others in [first.pop(s[0],()),last.pop(s[-1],())]:
                    for c in others:
                        if c not in remaining:continue
                        remaining.remove(c);stack.append(c);cc.add(c)
            if len(cc)>len(starts)+len(ends):agg.update(cc)
    for c in agg:
        seq=group[c];F[START,seq[0]]+=1;F[seq[-1],END]+=1
    packet=bytearray(header.pack(len(group)-len(agg),len(F)))
    for c,seq in group.items():
        if c not in agg:packet.extend(trace.pack(c,seq[0],seq[-1]))
    for (x,y),cnt in F.items():packet.extend(count.pack(x,y,cnt))
    return bytes(packet)
def receive(packets):
    # No original sequence, global trace lengths or cuts provided to receiver.
    F,S,T=Counter(),Counter(),Counter();prior={}
    for p in packets:
        a,b=header.unpack_from(p,0);assert len(p)==16*(1+a+b)
        for j in range(a):
            c,x,y=trace.unpack_from(p,16*(1+j))
            if c in prior:F[prior[c],x]+=1
            else:S[x]+=1
            prior[c]=y
        for j in range(b):
            x,y,n=count.unpack_from(p,16*(1+a+j));assert n>0
            if x==START:S[y]+=n
            elif y==END:T[x]+=n
            else:F[x,y]+=n
    T.update(prior.values())
    return F,S,T
def check(a,cuts,partial,totals,ref):
    parts=[encode(a[i:j],totals,partial) for i,j in zip(cuts,cuts[1:])]
    assert receive(parts)==ref
    return sum(map(len,parts)),hashlib.sha256(b"".join(parts)).hexdigest()
def main(folder,out):
    cat={r["log"]:r for r in rows(HERE/"v13/datasets.csv")}
    plans=defaultdict(list)
    for r in rows(HERE/"v13/plans.csv"):
        if r["H1"]=="0" and r["q"] in ("0",r["K"]):plans[r["name"]].append(r)
    result=[]
    for name in sorted(plans):
        tag,order=name.split("_")
        data=(folder/(name+".bin")).read_bytes()
        assert hashlib.sha256(data).hexdigest()==cat[tag]["sha_"+order]
        a=[(c,v)for c,v,_ in struct.iter_unpack("<qqq",data)];del data
        freq,ref=reference(a)
        assert sum(ref[0].values())+len(freq)==len(a)
        assert len(freq)==int(cat[tag]["M"]) and len(ref[0])==int(cat[tag]["Q"])
        for r in plans[name]:
            cuts=list(map(int,r["cuts"].split()));K=int(r["K"])
            assert len(cuts)==K+1 and cuts[0]==0 and cuts[-1]==len(a)
            assert all(int(r["l"])<=j-i<=int(r["u"]) for i,j in zip(cuts,cuts[1:]))
            size,sha=check(a,cuts,r["q"]!="0",freq,ref)
            assert size==int(r["bytes"])
            result.append(dict(name=name,K=K,mode="W" if r["q"]=="0" else "P",packets=K,bytes=size,sha256=sha,FST_match=1))
        del a,freq,ref
        print(name,"ok",flush=True)
    assert len(result)==152
    save(out/"packets.csv",result)
if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("--prepared",type=Path,required=True)
    cli.add_argument("--out",type=Path,required=True)
    a=cli.parse_args()
    assert __debug__;a.out.mkdir(exist_ok=True,parents=True)
    main(a.prepared,a.out)

