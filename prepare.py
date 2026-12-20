from pathlib import Path
import sys,os,csv,time,concurrent.futures as cf
sys.path.insert(0,'base/v13')
import prep
if __name__=='__main__':
 inputs=Path(sys.argv[1]); out=Path(sys.argv[2])
 for sub in ['input','results']: (out/sub).mkdir(parents=True,exist_ok=True)
 logs=list(csv.DictReader(open('base/v13/datasets.csv')))
 if '--main' in sys.argv: logs=logs[:16]
 with cf.ProcessPoolExecutor(3) as pool:
  tasks=[]
  for d in logs:
   source=inputs/(d['log']+'.xes')
   while not source.exists() and '--wait' in sys.argv: time.sleep(2)
   tasks.append(pool.submit(prep.parse,(d['log'],source,out)))
  for d,task in zip(logs,tasks):
   r=task.result()
   for k,v in d.items():assert v==str(r[k]),(k,v,r[k])
 print('Checked',len(tasks),'logs')
