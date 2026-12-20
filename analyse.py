"""Recompute summaries from saved CSVs. No web access or XES required."""
from pathlib import Path
import numpy as np, pandas as pd,sys
src=Path(sys.argv[1]); dst=Path(sys.argv[2]);dst.mkdir(exist_ok=True,parents=True)
def load(k,n):
 d=pd.read_csv(src/(k+'.csv'))
 assert len(d)==n,(k,len(d))
 return d
def save(k,d):d.to_csv(dst/(k+'.csv'),index=False,float_format='%.9g')
key=['name','K']
d=load('detail',64).set_index(key).sort_index()
ref=load('reference_checks',60)
assert ref.FST_ok.eq(1).all() and ref.groupby(key).sign.nunique().eq(1).all()
assert len(ref.groupby(key))==12
meta=pd.read_csv('base/v13/datasets.csv')
assert len(meta)==19
orig=pd.read_csv('base/v13/comparison.csv').query("H1==0 and sample=='new'").set_index(key).sort_index()
assert d.index.equals(orig.index) and d.P.eq(orig.R).all() and d.W.eq(orig.A).all()
assert (d.P<=d.W).all() and (d.W<=d.G).all() and (d.W<=d.U).all()
assert d.J.eq(d.W>d.P).all()
for cuts in ['even','u','g','w','p']:
 c=d.add_prefix('')[[cuts+'_'+m for m in 'UGWP']].copy()
 c.columns=list('UGWP')
 assert (c>=d[list('UGWP')]).all().all()
 assert (c.P<=c.W).all() and (c.W<=c.U).all() and (c.W<=c.G).all()
assert d.equal_certificate.eq(d.p_W==d.P).all()
s=load('synthetic',2160)
s[['prefix','seed','length','batch','private']]=s.name.str.split('_',expand=True)
m=load('matrix',480);large=load('large',2)
for a in (s,m,large,d.reset_index()):
 assert not a.duplicated(['name','K','slack']).any()
 assert a.J.eq(a.W>a.P).all() and (a.W>=a.P).all()
 assert ((a.path==-1)|(a.path==a.J)).all()
 assert ((a.equal_certificate==0)|(a.J==0)).all()
 assert ((a.path==-1)&(a.equal_certificate==0)).eq(a.combo_W).all()
for a in (s,m):
 a['gain']=a.W-a.P
 a['reply_percent']=100*a.gain/a.W
 a['total_percent']=100*a.gain/(a.W+16*a.N+8*a.K)
 a['fallback_H']=a.path.eq(-1)
 a['fallback_L']=a.equal_certificate.eq(0)
 a['log']=a.name.str.split('_').str[0]
 a['order']=a.name.str.split('_').str[1]
common=m.query('K in [8,10] and slack==10').set_index(key).sort_index()
assert common[d.columns[:10]].equals(d.iloc[:,:10])
def grid(a,cols):
 return a.groupby(cols,as_index=False).agg(settings=('J','size'),wins=('J','sum'),bytes_saved=('gain','sum'),full_H=('fallback_H','sum'),full_L=('fallback_L','sum'),full_C=('combo_W','sum'),median_reply_pct=('reply_percent','median'),max_reply_pct=('reply_percent','max'),max_total_pct=('total_percent','max'))
for col in [['K','slack'],['log'],['K'],['slack'],['order']]:save('by_'+'_'.join(col),grid(m,col))
for col in [['length','batch','private'],['private'],['length'],['batch']]:save('synthetic_'+'_'.join(col),grid(s,col))
D=(16*d.N+8*d.index.get_level_values('K')).sum()
totals=[]
for c in ['even','u','g','w','p']:
 for method in 'UGWP':
  col=c+'_'+method
  totals.append(dict(cuts=c,format=method,reply=d[col].sum(),dispatch=D,total=d[col].sum()+D,zstd_reply=d[col+'_z'].sum(),zstd_total=D+d[col+'_z'].sum()))
save('bytes',pd.DataFrame(totals))
for field in ['grid1','grid4','grid16','grid64','path']:
 assert (d[field].eq(-1)|d[field].eq(d.J)).all()
print('Tie test:',load('ties_test',6).sum().to_dict())
print('Synthetic wins',s.J.sum(),'real',m.J.sum(),'total saved',m.gain.sum())
print('Grid resolved',[(col,(d[col]!=-1).sum()) for col in ['grid1','grid4','grid16','grid64','path']])
print('Compressed W minus P',sum(d.w_W_z-d.p_P_z))
if 'static' in sys.argv:sys.exit()
draws=np.random.default_rng(20261219).integers(0,16,(50000,16))
paired=[];summ=[];sums=[];raw=[]
for kind in sys.argv[3:] or ['table','table_mixed','xes']:
 cols='EHLCJ' if kind=='xes' else 'EHLCJPFST'
 nr=len(cols);a=load(kind,64*nr*nr)
 assert a.FST_ok.eq(1).all() and set(a.method)==set(cols)
 assert not a.duplicated(key+['round','method']).any()
 assert (a[['load_ns','order_ns','plan_ns','workers_ns','merge_ns']].sum(axis=1)==a.total_ns).all()
 assert (a.local_ns+a.w_ns+a.path_ns<=a.plan_ns).all()
 assert a[a.method!='S'].dispatch.eq(16*a[a.method!='S'].name.str.split('_').str[0].map(meta.set_index('log').N)+8*a[a.method!='S'].K).all()
 assert a[a.method.isin(list('EHLCJP'))].groupby(key).cuts.nunique().eq(1).all()
 assert a.groupby(key+['method']).size().eq(nr).all()
 a['position']=[z.index(y) for z,y in zip(a.seq,a.method)]
 assert a.groupby(key+['method']).position.nunique().eq(nr).all()
 g=a.groupby(key+['method'])
 y=g[['total_ns','plan_ns','local_ns','path_ns','w_ns','workers_ns','merge_ns','load_ns','order_ns']].median()/1e6
 y.columns=[x.replace('_ns','_ms') for x in y.columns]
 g2=g[['sign','eq','path','full','reply','dispatch','balanced','small','large','regrouped']].first()
 assert g[g2.columns.tolist()].nunique().eq(1).all().all()
 r=y.join(g2).reset_index()
 r['source']=kind;raw.append(r)
 assert y.index.droplevel('method').unique().equals(d.index)
 for method in cols:
  p=r[r.method==method].set_index(key).sort_index()
  if method in 'EHLCJP':assert p.reply.eq(d.P).all()
  if method=='F':assert p.reply.eq(d.even_P).all()
  if method in 'EHLCJ':
   assert p.sign.eq(d.J).all()
   if method=='H':assert p.path.eq(d.path).all()
   if method in 'LC':assert p['eq'].eq(d.equal_certificate).all()
   assert (p.full==dict(E=1,H=(d.path==-1),L=(d.equal_certificate==0),C=d.combo_W,J=0)[method]).all()
  sums.append(dict(source=kind,method=method,total=p.total_ms.median(),plan=p.plan_ms.median(),local=p.local_ms.median(),screen=p.path_ms.median(),W_calls=p.full.sum(),reply=p.reply.sum(),dispatch=p.dispatch.sum(),balanced=(p.balanced==1).sum()))
 mat=y.total_ms.unstack().sort_index()
 assert len(mat)==64
 logs=mat.index.get_level_values('name').str.split('_').str[0]
 assert (np.array(logs)==np.repeat(sorted(set(logs)),4)).all()
 for a1,a2 in [('E','H'),('E','L'),('E','C'),('E','J'),('H','L'),('H','C'),('H','J'),('L','C'),('L','J'),('C','J')]+([] if kind=='xes' else [('P','F'),('P','S'),('P','T'),('P','L'),('P','C'),('P','J')]):
  red=100*(1-mat[a2]/mat[a1])
  bs=np.median(red.to_numpy().reshape(16,4)[draws],axis=(1,2))
  lo,hi=np.quantile(bs,[.025,.975])
  summ.append(dict(source=kind,reference=a1,method=a2,n=64,faster=(red>0).sum(),median_percent=red.median(),low=lo,high=hi,median_ms=(mat[a1]-mat[a2]).median(),logs_faster=(red.groupby(logs).median()>0).sum()))
  if a1=='E':
   for k,v in red.items():paired.append(dict(source=kind,name=k[0],K=k[1],method=a2,reduction_pct=v))
res=pd.DataFrame(summ)
print(res.round(3).to_string(index=False))
save('contrasts',res);save('per_setting',pd.concat(raw));save('medians',pd.DataFrame(sums));save('against_E',pd.DataFrame(paired))
sql=load('sql',144); assert sql.FST_ok.eq(1).all()
assert sql.total_ns.eq(sql[['load_ns','insert_ns','index_ns','query_ns']].sum(axis=1)).all()
sv=sql.groupby('log')[['load_ns','insert_ns','index_ns','query_ns','total_ns']].median()/1e6
sv.columns=sv.columns.str.replace('_ns','_ms')
save('sql_by_log',sv.reset_index()); print('SQLite (ms)',sv.median().to_dict())

# Exploratory breakdown by the branch taken by the combined method.
branch=[]
for source,a in pd.concat(raw).groupby('source'):
 t=a.pivot(index=key,columns='method',values='total_ms')
 code=a.query("method=='C'").set_index(key).path
 for value,label in [(-2,'equality'),(1,'path_yes'),(-1,'full_W'),(0,'path_no')]:
  b=t[code.reindex(t.index)==value]
  if len(b):
   branch.append(dict(source=source,branch=label,n=len(b),C_faster_than_L=(b.C<b.L).sum(),median_pct=(100*(1-b.C/b.L)).median()))
save('C_vs_L_by_branch',pd.DataFrame(branch))

# Reanalyse archived cost curves. This does not retime or rerun the fee solver.
plans=pd.read_csv('base/v13/plans.csv').query('H1==0 and q>=0').pivot(index=key,columns='q',values='bytes').reindex(d.index)
assert plans[0].eq(d.W).all() and plans.min(axis=1).eq(d.P).all()
assert (plans.count(axis=1)==d.index.get_level_values('K')+1).all()
fees=(plans[range(1,11)].rsub(plans[0],axis=0)/np.arange(1,11))
assert fees[1].eq(fees.max(axis=1)).all() and fees[1].eq(orig.h_star).all()
save('archived_costs',pd.DataFrame({'C0':plans[0],'C1':plans[1],'min_C':plans.min(axis=1),'first_full_q':plans.idxmin(axis=1),'critical_fee':fees.max(axis=1)}).reset_index())
