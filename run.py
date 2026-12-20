from pathlib import Path
import subprocess as sp,csv,json,sys,os,platform,time,hashlib,sqlite3
root=Path(sys.argv[1]); raw=Path(sys.argv[2]);dest=Path(sys.argv[3]);dest.mkdir(exist_ok=True,parents=True)
exe=root/'bench'
ds=list(csv.DictReader(open('base/v13/datasets.csv')))
cat=json.load(open('base/v13/catalog.json'))
truth={(x['name'],int(x['K'])):x for x in csv.DictReader(open('base/v13/comparison.csv')) if x['H1']=='0'}
head='source,name,K,round,seq,method,sign,eq,path,full,reply,dispatch,load_ns,order_ns,plan_ns,local_ns,path_ns,w_ns,workers_ns,merge_ns,total_ns,small,large,balanced,regrouped,FST_ok,cuts'
def call(d,source,order,k,methods,rounds,seed):
 tag=d['log'];name=tag+'_'+order
 sql=root/'results'/(tag+'_sql.csv')
 file=raw/(tag+'.xes') if source!='table' else root/(tag+'.bin')
 return sp.check_output([exe,source,file,name,sql,d['sha_'+order],methods,str(k),str(rounds),str(seed)],text=True)
for mode in sys.argv[4:]:
 if mode=='prepare':
  for d in ds:
   tag=d['log']
   with open(raw/(tag+'.xes'),'rb') as fp: assert hashlib.file_digest(fp,'sha256').hexdigest()==cat[tag]['sha256']
   call(d,'prepare','CASE',8,root/(tag+'.bin'),0,0)
  continue
 assert mode in ('table','xes','reference')
 info={'CPU':next(x.split(':')[1].strip() for x in open('/proc/cpuinfo') if 'model name' in x),'available_cpus':len(os.sched_getaffinity(0)),'kernel':platform.release(),'python':platform.python_version(),'SQLite':sqlite3.sqlite_version,'compiler':sp.check_output(['g++','--version'],text=True).splitlines()[0]}
 (dest/'platform.json').write_text(json.dumps(info,indent=2))
 tags=ds[16:] if mode=='reference' else ds[:16]
 methods='EHLCJ' if mode=='xes' else 'EHLCJPFST'
 with open(dest/(mode+'.csv'),'x') as f:
  print(head,file=f)
  for i,d in enumerate(tags):
   for j,order in enumerate(['CASE','TIME']):
    for k in [8,10]:
     s=call(d,'xes' if mode=='xes' else 'table',order,k,methods,len(methods),15000+100*i+j*20+k)
     rows=list(csv.DictReader([head]+s.splitlines()))
     assert len(rows)==len(methods)**2
     for x in rows:
      gold=truth[x['name'],k]
      if x['method'] in 'EHLCJ':assert int(x['sign'])==int(gold['saved']=='True')
      if x['method'] not in 'FST':assert x['reply']==gold['R']
      if x['method']=='H':assert int(x['path'])=={'no':0,'yes':1,'open':-1}[gold['path_at0']]
     print(s,file=f,end='',flush=True)
     print(mode,d['log'],order,k,'OK',time.strftime('%H:%M:%S'),flush=True)
