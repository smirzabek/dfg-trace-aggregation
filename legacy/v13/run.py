"""Run inside the unpacked folder. Use --input folder or --download for raw log replay."""
from pathlib import Path
import argparse,sys,subprocess as sp,concurrent.futures as cf,tempfile,hashlib
from compare import rows,planmap,breakpoint,compare
from prep import catalog,checksum,prep,save
from examples import examples
from ties import variants
from fractions import Fraction
base=Path(__file__).resolve().parent
def main():
    cli=argparse.ArgumentParser()
    options=cli.add_mutually_exclusive_group()
    options.add_argument('--input',type=Path)
    options.add_argument('--download',action='store_true')
    options.add_argument('--quick',action='store_true')
    cli.add_argument('--jobs',type=int,default=3)
    args=cli.parse_args()
    if not __debug__ or sys.version_info<(3,11) or args.jobs<1 or sys.byteorder!='little':
        raise ValueError('Need Python 3.11+, little endian, --jobs >=1 and assertions on.')
    if (base/'SHA256SUMS').exists():
        for line in (base/'SHA256SUMS').read_text().splitlines():
            sha,name=line.split('  ',1)
            if checksum(base/name)!=sha:raise ValueError('File changed '+name)
    full=bool(args.input or args.download)
    def pool(fn,items):
        with cf.ThreadPoolExecutor(args.jobs) as ex:return list(ex.map(fn,items))
    with tempfile.TemporaryDirectory(prefix='audit13_') as folder:
        tmp=Path(folder);out=tmp/'results';out.mkdir();(tmp/'input').mkdir()
        def match(names):
            for name in names.split():
                v=name+'.csv'
                assert rows(base/v)==rows(out/v),v
                print('OK',v,flush=True)
        examples(out);compare(out)
        match('counterexample minimax comparison summary')
        if args.quick:return
        def compile1(x):
            sp.run(['g++','-std=c++17','-O3','-Wall',base/(x+'.cpp'),'-o',tmp/x],check=True)
        pool(compile1,['test_limits','joint']+(['limits','engine','bounds'] if full else []))
        for src,dest in [('test_limits','exhaustive'),('joint','joint')]:
            with (out/(dest+'.csv')).open('wb')as file:sp.run([tmp/src],stdout=file,check=True)
            match(dest)
        if not full:return
        tags=list(catalog)
        source=args.input.resolve() if args.input else tmp/'input'
        prep(tags,source,tmp,args.download,min(2,args.jobs));match('datasets')
        for alt in (False,True):
            root=variants(tmp,tags) if alt else tmp
            names=[t+'_'+o for t in tags if not alt or catalog[t]['group']=='new' for o in ('CASE','TIME')]
            def run_case(name):
                file=root/'input'/(name+'.bin')
                s=sp.check_output([tmp/'limits',file,name],text=True)
                sp.run([tmp/'engine',root,name],check=True,stderr=sp.DEVNULL)
                if not alt:sp.run([tmp/'bounds',root,name],check=True)
                return s.strip().splitlines()
            data=[v for chunk in pool(run_case,names)for v in chunk]
            tag='runs2' if alt else 'runs'
            (out/(tag+'.csv')).write_text('name,N,M,K,l,u,L,U\n'+'\n'.join(sorted(data))+'\n')
            match(tag)
            plans=[r for name in names for r in rows(root/'results'/(name+'_plans.csv'))]
            if not alt:
                assert plans==rows(base/'plans.csv')
                allbounds=[r for name in names for r in rows(root/'results'/(name+'_bounds.csv'))]
                assert allbounds==rows(base/'bounds.csv')
                print('OK plans.csv and bounds.csv',flush=True)
            else:
                prof=planmap(plans)
                for row in rows(base/'ties.csv'):
                    w=prof[row['log']+'_'+row['order'],row['K'],row['H1']]
                    K=int(row['K']);h=breakpoint(w,K)
                    assert (w[0],w[K],w[-1])==tuple(int(row['reversed_'+v])for v in ['A','R','Bplus'])
                    assert h==Fraction(int(row['reversed_h_num']),int(row['reversed_h_den']))
                    assert w[0]-min(w[q]+16*q for q in range(K+1))==int(row['reversed_net16'])
                print('OK tie reversal, all breakpoints and charges',flush=True)
        print('All log comparisons passed.',flush=True)
if __name__=='__main__':main()
