"""Descriptive trace profiles. Splits at even cuts are measured before optimisation."""
from pathlib import Path
import sys, numpy as np,pandas as pd
root=Path(sys.argv[1]);dest=Path(sys.argv[2])
mat=pd.read_csv(dest/'matrix.csv')
out=[]
for name,v in mat.groupby('name'):
 tag,order=name.split('_')
 a=np.fromfile(root/'input'/(name+'.bin'),dtype='<i8').reshape(-1,3)
 c=a[:,0];n=len(c);le=np.bincount(c);m=len(le)
 assert le.min()>0 and len(a)==v.N.iloc[0] and m==v.M.iloc[0]
 pos=np.arange(n);f=np.full(m,n);last=np.zeros(m,dtype=np.int64)
 np.minimum.at(f,c,pos);np.maximum.at(last,c,pos)
 start=a[f,1];end=a[last,1]
 assert len(set(start))==v.starts.iloc[0] and len(set(end))==v.ends.iloc[0]
 for k,part in v.groupby('K'):
  cuts=np.arange(1,k)*n//k
  spl=(np.searchsorted(cuts,f,side='right')!=np.searchsorted(cuts,last,side='right'))
  out.append(dict(log=tag,order=order,K=k,N=n,M=m,len_mean=np.mean(le),len_median=np.median(le),
           p95=np.quantile(le,.95),max_length=le.max(),single=sum(le==1),start_count=len(set(start)),
           end_count=len(set(end)),distinct_endpoint_pairs=len(set(zip(start,end))),even_split=spl.sum(),
           even_split_share=spl.mean(),positive_out_of_3=part.J.sum(),gain_across_3=(part.W-part.P).sum()))
df=pd.DataFrame(out)
df.to_csv(dest/'features.csv',index=False)
print(df.groupby('order').even_split_share.median())
print(df.groupby('log')[['len_mean','len_median','p95','max_length']].first().round(1))
