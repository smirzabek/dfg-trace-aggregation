"""Reproduce the article and supplement. Run from a fresh extraction."""
from pathlib import Path
import argparse,subprocess as sp,tempfile,sys,hashlib,json,os
home=Path(__file__).resolve().parent
sys.path.insert(0,str(home/"v13"))
from prep import prep,catalog,checksum
from compare import rows
def main():
    p=argparse.ArgumentParser()
    g=p.add_mutually_exclusive_group()
    g.add_argument("--quick",action="store_true")
    g.add_argument("--input",type=Path,help="directory with 19 original XES files")
    g.add_argument("--download",action="store_true")
    p.add_argument("--measure",type=Path,help="new measurement folder; requires --input or --download")
    p.add_argument("--cpu",type=int)
    a=p.parse_args()
    if not __debug__ or sys.version_info<(3,11) or sys.byteorder!="little":raise RuntimeError("Python 3.11+, little endian and assertions enabled required")
    full=a.input or a.download
    if a.measure and not full:p.error("--measure requires logs")
    if a.measure and a.measure.exists():p.error("Choose a new directory.")
    if (home/"SHA256SUMS").exists():
        for q in (home/"SHA256SUMS").read_text().splitlines():
            digest,filename=q.split("  ",1)
            assert checksum(home/filename)==digest,filename
        print("SHA-256 OK",flush=True)
    run=lambda *cmd:sp.run(cmd,check=True,cwd=home)
    py=lambda name,*args:run(sys.executable,home/name,*args)
    with tempfile.TemporaryDirectory() as t:
        d=Path(t);(d/"results").mkdir();(d/"input").mkdir()
        orig=home/"results"
        def match(*names):
            for name in names:
                f=name+".csv"
                assert rows(orig/f)==rows(d/"results"/f),f
                print("Verified",f,flush=True)
        py("pipeline/analyse.py","--out",d/"new")
        for f in ["summary.csv","ablation.csv","paired.csv"]:
            assert rows(home/"pipeline/results"/f)==rows(d/"new"/f),f
        print("Verified 2752 pipeline observations, masks and summaries.",flush=True)
        py("examples_review.py",d/"results")
        match("graph_gap","twins_encoded")
        for f in ["clock.csv","memory.csv","packets.csv"]:
            (d/"results"/f).write_bytes((orig/f).read_bytes())
        py("summary.py",d/"results")
        match("paired","summary")
        if a.quick:
            py("v13/run.py","--quick")
            return
        test=d/"test_plans"
        run("g++","-std=c++17","-O2",home/"pipeline/test_plans.cpp","-o",test)
        with (d/"test_plans.csv").open("wb") as f:
            sp.run([test],stdout=f,check=True)
        assert rows(home/"pipeline/results/test_plans.csv")==rows(d/"test_plans.csv")
        print("Verified optimized costs, traceback and masks by enumeration.",flush=True)
        exe=d/"invariants"
        run("g++","-std=c++17","-O2","-fsanitize=undefined","-fno-sanitize-recover=undefined",home/"invariants.cpp","-o",exe)
        with (d/"results"/"independent.csv").open("wb")as f:
            sp.run([exe],stdout=f,check=True)
        match("independent")
        eq=d/"equality"
        run("g++","-std=c++17","-O3",home/"equality.cpp","-o",eq)
        with (d/"results"/"equality.csv").open("wb") as f:
            sp.run([eq],stdout=f,stderr=sp.DEVNULL,check=True)
        match("equality")
        if full:
            raw=a.input.resolve() if a.input else d/"xes"
            if a.download:raw.mkdir()
            prep(list(catalog),raw,d,a.download,2)
            assert rows(home/"v13/datasets.csv")==rows(d/"results/datasets.csv")
            py("packets.py","--prepared",d/"input","--out",d/"results")
            match("packets")
            py("v13/run.py","--input",raw,"--jobs","2")
            if a.measure:
                out=a.measure.resolve()
                extra=[] if a.cpu is None else ["--cpu",str(a.cpu)]
                py("measure.py","--prepared",d/"input","--out",out,*extra)
                (out/"packets.csv").write_bytes((d/"results/packets.csv").read_bytes())
                py("summary.py",out)
        else:
            py("v13/run.py")
    print("Checks completed.")
if __name__=="__main__":main()

