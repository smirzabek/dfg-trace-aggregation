import csv,sys,subprocess as sp
from pathlib import Path
root=Path(sys.argv[1]);dest=Path(sys.argv[2])
with (dest/'sql.csv').open('x') as w:
 print('log,sqlite,round,N,load_ns,insert_ns,index_ns,query_ns,total_ns,FST_ok',file=w)
 for row in list(csv.DictReader(open('base/v13/datasets.csv')))[:16]:
  tag=row['log']
  text=sp.check_output([root/'sql',root/(tag+'.bin'),tag,root/'results'/(tag+'_sql.csv')],text=True)
  assert len(text.splitlines())==9
  print(text,end='',file=w,flush=True)
  print(tag,'SQL timed',flush=True)
