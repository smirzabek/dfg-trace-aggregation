"""End-to-end experiment. XES inputs are local, hash-checked and never transmitted externally."""
import csv, hashlib, sys, os, json, argparse, platform, subprocess as sp, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v13'))
from prep import prep,checksum,catalog
from compare import rows
def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('--input',type=Path,required=True)
    cli.add_argument('--out',type=Path,required=True)
    cli.add_argument('--oracle',type=Path,help='reuse SQL oracle from a previous run of prep.py')
    cli.add_argument('--only',choices=['main','control','all'],default='all')
    args=cli.parse_args()
    assert __debug__ and sys.byteorder=='little'
    ds={r['log']:r for r in rows(root/'v13/datasets.csv')}
    tests={(r['name'],int(r['K'])):r for r in rows(root/'v13/comparison.csv') if r['H1']=='0'}
    tags=[t for t in ds if args.only=='all' or (args.only=='main')==(catalog[t]['group']=='new')]
    for t in tags: assert checksum(args.input/(t+'.xes'))==catalog[t]['sha256'],t
    dst=args.out; dst.mkdir(exist_ok=False,parents=True)
    env=dict(cpu=next(x.split(':',1)[-1].strip() for x in Path('/proc/cpuinfo').read_text().splitlines() if x.startswith('model name')),
           kernel=platform.release(),machine=platform.machine(),logical_cpus=sorted(os.sched_getaffinity(0)),
           compiler=sp.check_output(['g++','--version'],text=True).splitlines()[0],flags='-std=c++17 -Wall -O3 -pthread',
           python=platform.python_version(),libs=['expat','z','crypto'],transport='TCP loopback 127.0.0.1',
           table_main_rounds=8,table_control_rounds=4,xes_main_rounds=4,warmup=1,only=args.only)
    (dst/'platform.json').write_text(json.dumps(env,indent=2)+'\n')
    head='source,name,K,round,sequence,method,screen,sign,reply_bytes,dispatch_bytes,load_ns,order_ns,plan_ns,screen_ns,w_ns,workers_ns,merge_ns,total_ns,FST_ok,cuts'
    with tempfile.TemporaryDirectory() as temp:
        tmp=Path(temp);exe=tmp/'pipeline'
        if not args.oracle:
            (tmp/'input').mkdir();(tmp/'results').mkdir()
            prep(tags,args.input,tmp,False,2);args.oracle=tmp/'results'
        sp.run(['g++',*env['flags'].split(),root/'pipeline/run.cpp','-o',exe,'-lexpat','-lz','-lcrypto'],check=True)
        with (dst/'timings.csv').open('w')as out,(dst/'local.csv').open('w')as loc:
            print(head,file=out);print('name,K,must_mask,may_mask,screen',file=loc)
            for t in tags:
                xes=args.input/(t+'.xes');binfile=tmp/(t+'.bin')
                sp.run([exe,'prepare',xes,binfile,ds[t]['sha_CASE'],ds[t]['sha_TIME']],check=True)
                print('Verified both row orders for',t,flush=True)
            for sample in ['new','original']:
                for mode in (['table','xes'] if sample=='new' else ['table']):
                    for t in tags:
                        if catalog[t]['group']!=sample:continue
                        raw=mode=='xes'
                        rounds=4 if raw or sample!='new' else 8
                        src=args.input/(t+'.xes') if raw else tmp/(t+'.bin')
                        for order in ('CASE','TIME'):
                            name=t+'_'+order
                            cmds=[exe,mode,src,name,str(rounds),args.oracle/(t+'_sql.csv'),ds[t]['sha_'+order]]
                            res=sp.run(cmds,capture_output=True,text=True)
                            if res.returncode:raise RuntimeError((name,res.stderr))
                            data=list(csv.DictReader([head]+res.stdout.splitlines()))
                            assert len(data)==2*rounds*(2 if raw else 4)
                            for r in data:
                                k=int(r['K']);gold=tests[name,k];m=r['method']
                                if m in 'EH':assert int(r['sign'])==int(gold['saved']=='True')
                                if m=='H':assert int(r['screen'])=={'yes':1,'no':0,'open':-1}[gold['path_at0']]
                                if m!='F':assert r['reply_bytes']==gold['R']
                                assert int(r['reply_bytes'])>=int(gold['R'])
                                assert int(r['FST_ok'])==1
                            print(res.stdout,end='',file=out,flush=True)
                            if not raw:print(res.stderr,end='',file=loc,flush=True)
                            print(mode,name,len(data),'verified',flush=True)
if __name__=='__main__':main()
