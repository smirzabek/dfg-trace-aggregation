"""Compare two complete decisions and the three-way test, H0 h=0."""
from pathlib import Path
import argparse,csv,subprocess as sp,os,hashlib,tempfile,sys,json,platform,time
from datetime import datetime,timezone
here=Path(__file__).resolve().parent
def rows(p):
    with p.open(encoding="utf-8-sig") as f:return list(csv.DictReader(f))
def main():
    a=argparse.ArgumentParser()
    a.add_argument("--prepared",type=Path,required=True)
    a.add_argument("--out",type=Path,required=True)
    a.add_argument("--cpu",type=int,default=None)
    a.add_argument("--rounds",type=int,default=12)
    a.add_argument("--sample",choices=["new","original","all"],default="all")
    args=a.parse_args()
    assert __debug__ and args.rounds>0 and sys.byteorder=="little"
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=True)
    key={(r["name"],int(r["K"])):r for r in rows(here/"v13/comparison.csv") if r["H1"]=="0" and args.sample in (r["sample"],"all")}
    tag={r["log"]:r for r in rows(here/"v13/datasets.csv")}
    names=sorted(set(n for n,k in key),key=lambda n:(key[n,8]["sample"],n))
    for name in names:
        log,order=name.split("_");f=args.prepared/(name+".bin")
        assert hashlib.sha256(f.read_bytes()).hexdigest()==tag[log]["sha_"+order]
    header="name,K,round,order,method,answer,A,R,time_ns,requested_bytes"
    uname=platform.uname()
    env=dict(host_cpu=next(line.split(":",1)[1].strip() for line in Path("/proc/cpuinfo").read_text().splitlines() if line.startswith("model name")),system=uname.system,release=uname.release,arch=uname.machine,python=platform.python_version(),compiler=sp.check_output(["g++","--version"],text=True).splitlines()[0],flags="-std=c++17 -O3",rounds=args.rounds,affinity=args.cpu,sample=args.sample)
    (out/"platform.json").write_text(json.dumps(env,indent=2)+"\n")
    with tempfile.TemporaryDirectory() as d:
        files={"clock":Path(d)/"time","memory":Path(d)/"heap"}
        for m,path in files.items():
            args1=["g++","-std=c++17","-O3"]+([] if m=="clock" else ["-DHEAP_PROBE"])
            sp.run([*args1,here/"bench.cpp","-o",path],check=True)
        if args.cpu is not None:
            os.sched_setaffinity(0,{args.cpu})
            assert os.sched_getaffinity(0)=={args.cpu}
        for m,path in files.items():
            count=args.rounds if m=="clock" else 1
            with (out/(m+".csv")).open("w") as dst:
                print(header,file=dst)
                for i,n in enumerate(names,1):
                    answer=sp.check_output([path,args.prepared/(n+".bin"),n,str(count)],text=True)
                    data=list(csv.DictReader([header]+answer.splitlines()))
                    assert len(data)==2*count*3
                    for q in data:
                        e=key[n,int(q["K"])]
                        assert (q["A"],q["R"])==(e["A"],e["R"])
                        gold=({"yes":1,"no":0,"open":-1}[e["path_at0"]] if q["method"]=="S" else int(int(e["A"])>int(e["R"])))
                        assert int(q["answer"])==gold
                    print(answer,end="",file=dst,flush=True)
                    print(m,i,n,flush=True)
if __name__=="__main__":main()

