"""Offline checks for cross-version statistics in the paper. Run from the archive root."""
import csv, pathlib, collections
def read(p):
 with open(p,encoding="utf-8") as f:return list(csv.DictReader(f))
d=read('results/detail.csv')
a=[r for r in read('legacy/pipeline/results/ablation.csv') if r['sample']=='new']
key=lambda r:(r['name'],r['K'])
labels={'-1':'open','0':'no','1':'yes'}
b={key(t):t for t in a}
assert len(b)==len(a)==len(d)==64
for r in d:
 v=b[key(r)]
 assert labels[r['path']]==v['path'] and labels[r['grid16']]==v['grid']
 assert int(r['W'])-int(r['P'])==int(v['saved_bytes'])
for col in ('grid1','grid4','grid16','grid64','path'):
 print(col,collections.Counter(labels[r[col]] for r in d))
print('Local',collections.Counter(v['local'] for v in a))
g=[int(r['W'])-int(r['P']) for r in d]
assert sum(g)==800 and sum(x>0 for x in g)==20
for field in ['w_W_z','p_P_z']:
 print(field,sum(int(r[field]) for r in d))
ties=[r for r in read('base/v13/comparison.csv') if r['sample']=='new' and r['H1']=='0']
m=collections.Counter((int(r['A'])>int(r['R']),int(r['reversed_h'])>0) for r in ties)
print('Ordinary and reversed strict decisions',m)
assert len(ties)==64 and sum(x!=y for (x,y),n in m.items() for _ in range(n))==13
print('Break-even charge',collections.Counter(r['critical_fee'] for r in read('summary/archived_costs.csv')))
print('All checks passed.')
