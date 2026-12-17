"""Descriptive statistics. One median for each method and scenario."""
from pathlib import Path
import json,argparse,csv,sys,itertools,collections,statistics as s,math
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE/"v13"))
from prep import save
from compare import rows
def key(r):return (r["name"],int(r["K"]))
def series(r):return key(r)+(r["method"],)
def family(n):
    t=n.split("_")[0]
    for label,group in [("2013",("c13","o13","i13")),("2015",("m1","m2","m3","m4","m5")),("2020",("pt20","dd20","id20","rp20","tp20"))]:
        if t in group:return label
    return t
def quant(x):
    med=s.median(x)
    a,b,c=s.quantiles(x,n=4,method="inclusive")
    return med,a,c
def report(d,partial=False):
    a=collections.defaultdict(list)
    expected={key(r):r for r in rows(HERE/"v13/comparison.csv") if r["H1"]=="0"}
    sets=rows(d/"clock.csv")
    for r in sets:
        e=expected[key(r)]
        assert r["A"]==e["A"] and r["R"]==e["R"]
        assert int(r["answer"])==({"yes":1,"no":0,"open":-1}[e["path_at0"]] if r["method"]=="S" else int(e["saved"]=="True"))
        a[series(r)].append(int(r["time_ns"])/1e6)
    mem={} if partial else {series(r):int(r["requested_bytes"]) for r in rows(d/"memory.csv")}
    ver={key(r)+(r["mode"],):r for r in rows(d/"packets.csv")}
    vals=[]
    for (n,k),r in expected.items():
        if (n,k,"H") not in a:continue
        item=dict(name=n,K=k,sample=r["sample"],family=family(n),decision=r["path_at0"],A=int(r["A"]),R=int(r["R"]),saved=int(r["A"])-int(r["R"]))
        for mode in "WP":
            q=ver[n,k,mode];assert int(q["bytes"])==item["A" if mode=="W" else "R"] and int(q["FST_match"])==1
        for m in "SEH":
            v=a[n,k,m];assert len(v)==12
            med,left,right=quant(v)
            item.update({m+"_ms":med,m+"_q1":left,m+"_q3":right})
            if not partial:item[m+"_bytes"]=mem[n,k,m]
        item["ratio"]=item["E_ms"]/item["H_ms"]
        item["within_round_faster"]=sum(h<e for e,h in zip(a[n,k,"E"],a[n,k,"H"]))
        vals.append(item)
    groups=[]
    def ag(label,r):
        if not r:return
        summary=dict(group=label,settings=len(r),known=sum(t["decision"]!="open" for t in r),profitable=sum(t["saved"]>0 for t in r),hybrid_faster=sum(t["ratio"]>1 for t in r),ratio_min=min(t["ratio"] for t in r),ratio_max=max(t["ratio"] for t in r))
        for col in ["S_ms","E_ms","H_ms","ratio"]+([] if partial else ["S_bytes","E_bytes","H_bytes"]):
            v=[t[col] for t in r];m,b,c=quant(v)
            summary.update({col+"_median":m,col+"_q1":b,col+"_q3":c,col+"_max":max(v)})
        summary["sum_E_ms"]=sum(t["E_ms"] for t in r)
        summary["sum_H_ms"]=sum(t["H_ms"] for t in r)
        summary["sum_ratio"]=summary["sum_E_ms"]/summary["sum_H_ms"]
        summary["faster_hybrid_rounds"]=sum(t["within_round_faster"] for t in r)
        groups.append(summary)
    d0=[r for r in vals if r["sample"]=="new"]
    assert len(d0)==64
    ag("main",d0)
    for g in ("known","open","yes","no","CASE","TIME","8","10"):
        ag(g,[t for t in d0 if t["decision"]==g or (g=="known" and t["decision"]!="open") or t["name"].endswith(g) or str(t["K"])==g])
    for fam in sorted({t["family"] for t in d0}):
        ag("without_"+fam,[t for t in d0 if t["family"]!=fam])
    ag("controls",[t for t in vals if t["sample"]!="new"])
    if not partial:
        assert len(vals)==76
        assert len(sets)==76*12*3 and len(mem)==76*3
        for name in set(r["name"] for r in vals):
            for k in [8,10]:
                assert len(set(x["order"] for x in sets if key(x)==(name,k)))==6
        save(d/"paired.csv",vals);save(d/"summary.csv",groups)
    for v in groups:
        fmt=lambda x:round(x,3)
        print(v["group"],v["settings"],v["known"],v["profitable"],v["hybrid_faster"],*[fmt(v[c+"_median"])for c in ("S_ms","E_ms","H_ms","ratio")],*[fmt(v[q]) for q in ("ratio_q1","ratio_q3","sum_ratio")],*([round(v[c+"_bytes_median"]/1048576,3) for c in "SEH"] if not partial else []))
    print("packets",len(ver),sum(int(r['packets'])for r in ver.values()))
    print("max percent",max(100*t["saved"]/t["A"]for t in d0))
    print("min/max saved",min(t['saved']for t in d0 if t['saved']),max(t['saved']for t in d0))
    print("max absolute",[(t["name"],t["K"],t["A"],t["R"]) for t in d0 if t["saved"]==144])
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("path",nargs="?",type=Path,default=HERE/"results")
    p.add_argument("--partial",action="store_true")
    opt=p.parse_args()
    report(opt.path,opt.partial)

