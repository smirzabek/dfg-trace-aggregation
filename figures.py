"""Two data-only plots for the report. Python, Matplotlib and archived CSVs."""
import numpy as np,pandas as pd,sys
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import LinearSegmentedColormap
src=Path(sys.argv[1]); dst=Path(sys.argv[2]);dst.mkdir(parents=True,exist_ok=True)
colors=['#182c49','#00796c','#ba5c25','#6b4f94']
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':9,'axes.spines.top':False,'axes.spines.right':False,'axes.edgecolor':'#a6b3bf','text.color':colors[0],'axes.labelcolor':colors[0],'xtick.color':colors[0],'ytick.color':colors[0],'pdf.fonttype':42})
def export(f,n):
 for typ in ['png','pdf']:f.savefig(dst/(n+'.'+typ),dpi=600,bbox_inches='tight',pad_inches=.06)
 plt.close(f)
m=pd.read_csv(src/'matrix.csv')
tab=m.groupby(['slack','K']).J.sum().unstack()
fig,ax=plt.subplots(figsize=(6.3,1.94))
ax.imshow(tab,aspect='auto',vmin=0,vmax=20,cmap=LinearSegmentedColormap.from_list('green',['#f1f6f8','#9dd4cc','#006657']))
ax.set_xticks(range(5),[f'K = {x}' for x in tab.columns]);ax.xaxis.tick_top()
ax.set_yticks(range(3),[f'±{x}%' for x in tab.index]);ax.tick_params(length=0,pad=7)
ax.set_xticks(np.arange(.5,5,1),minor=True);ax.set_yticks(np.arange(.5,3,1),minor=True)
ax.tick_params(which='minor',length=0);ax.grid(which='minor',lw=1.5,c='white')
for side in ax.spines:ax.spines[side].set_visible(False)
for i in range(3):
 for j in range(5):
  v=tab.iloc[i,j]
  ax.text(j,i,f'{v} / 32',ha='center',va='center',weight='bold',color='white' if v>=15 else colors[0])
export(fig,'K_slack')
if not (dst/'contrasts.csv').exists():sys.exit()
x=pd.read_csv(dst/'contrasts.csv')
fig,axs=plt.subplots(1,2,figsize=(6.45,2.2),layout='constrained')
for ax,run,label in zip(axs,['table','xes'],['Stored table','XES file']):
 rows=x[(x.source==run)&(x.reference=='E')].set_index('method')
 ax.axvline(0,c='#647487',lw=.8,ls='--');ax.grid(axis='x',c='#e0e7eb',lw=.6)
 for idx,method in enumerate(['H','L','C','J']):
  r=rows.loc[method]
  ax.errorbar(r.median_percent,idx,xerr=[[r.median_percent-r.low],[r.high-r.median_percent]],fmt='o',c=colors[idx],lw=1.7,capsize=3,markersize=5)
 ax.set_yticks(range(4),['H','E′','C','J']);ax.set_ylim(3.65,-.65);ax.set_title(label,fontsize=10);ax.set_xlabel('Time reduction vs E (%)',fontsize=9);ax.margins(x=.12)
export(fig,'timing')
