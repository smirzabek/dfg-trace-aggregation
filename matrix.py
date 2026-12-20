from pathlib import Path
import subprocess as sp,csv,sys,time
root=Path(sys.argv[1]);dest=Path(sys.argv[2]);dest.mkdir(exist_ok=True,parents=True)
ds=list(csv.DictReader(open('base/v13/datasets.csv')))
head='name,N,M,K,slack,starts,ends,broken,W,P,equal_certificate,path,combo_W,J'
detail=',U,G,'+','.join(f'{c}_{m}{post}' for c in ['even','u','g','w','p'] for post in ['','_z'] for m in ['U','G','W','P'])+',grid1,grid4,grid16,grid64'
for mode in sys.argv[3:]:
 out=dest/(mode+'.csv')
 with out.open('x') as f:
  f.write(head+(detail if mode=='detail' else '')+'\n')
  if mode in ('synthetic','large'):
   f.write(sp.check_output([root/'design',mode],text=True))
  else:
   for d in ds[:16]:
    tag=d['log'];sql=root/'results'/(tag+'_sql.csv')
    for order in ['CASE','TIME']:
     name=tag+'_'+order
     x=sp.check_output([root/'design',mode,root/'input'/(name+'.bin'),name,sql],text=True)
     f.write(x);f.flush()
     print(mode,name,'OK',time.strftime('%H:%M:%S'),flush=True)
 count={'detail':64,'matrix':480,'synthetic':2160,'large':2}[mode]
 assert len(list(csv.DictReader(out.open())))==count
 print(mode,count,'complete',flush=True)
