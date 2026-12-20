"""Check reference logs without timing inferences."""
from pathlib import Path
import sys,subprocess as sp,csv
root=Path(sys.argv[1]);dest=Path(sys.argv[2])
ref=list(csv.DictReader(open('base/v13/datasets.csv')))[16:]
gold={(r['name'],int(r['K'])):r for r in csv.DictReader(open('base/v13/comparison.csv')) if r['H1']=='0'}
head='source,name,K,round,seq,method,sign,eq,path,full,reply,dispatch,load_ns,order_ns,plan_ns,local_ns,path_ns,w_ns,workers_ns,merge_ns,total_ns,small,large,balanced,regrouped,FST_ok,cuts'
cols=[k for k in head.split(',') if not k.endswith('_ns') and k not in ['seq','round']]
with (dest/'reference_checks.csv').open('x') as f:
 w=csv.DictWriter(f,cols,extrasaction='ignore');w.writeheader()
 for d in ref:
  tag=d['log']
  for order in ['CASE','TIME']:
   name=tag+'_'+order
   for k in (8,10):
    args=[root/'bench','table',root/(tag+'.bin'),name,root/'results'/(tag+'_sql.csv'),d['sha_'+order],'EHLCJ',str(k),'1','477']
    a=sp.check_output(args,text=True)
    for row in csv.DictReader([head]+a.splitlines()):
     assert int(row['sign'])==int(gold[name,k]['saved']=='True')
     assert row['reply']==gold[name,k]['R']
     w.writerow(row)
    f.flush()
    print(name,k,'ok',flush=True)
