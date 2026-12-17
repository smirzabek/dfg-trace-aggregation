"""Validate paired designs, recompute results, and save descriptive summaries."""
from pathlib import Path
from collections import defaultdict,Counter
import csv,sys,statistics as st,argparse
here=Path(__file__).resolve().parent
root=here.parent
sys.path.insert(0,str(root/'v13'))
from prep import save
from compare import rows
MD=st.median
stages=['load','order','plan','screen','w','workers','merge','total']
def run(data,out,partial=False):
    gold={(r['name'],int(r['K'])):r for r in rows(root/'v13/comparison.csv')if r['H1']=='0'}
    cohort={(r['name'],int(r['K'])):r for r in rows(root/'results/paired.csv')}
    logs={r['log']:r for r in rows(root/'v13/datasets.csv')}
    ds=defaultdict(lambda:defaultdict(list))
    for x in rows(data/'timings.csv'):
        a,n,k,m=x['source'],x['name'],int(x['K']),x['method']
        r=gold[n,k];t,norder=n.split('_');N=int(logs[t]['N'])
        assert x['FST_ok']=='1' and int(x['dispatch_bytes'])==16*N+8*k
        assert int(x['total_ns'])==sum(int(x[j+'_ns'])for j in ('load','order','plan','workers','merge'))
        cuts=list(map(int,x['cuts'].split()))
        assert len(cuts)==k+1 and not cuts[0] and cuts[-1]==N
        assert all(9*N//(10*k)<=j-i<=(11*N+10*k-1)//(10*k)for i,j in zip(cuts,cuts[1:]))
        if m in 'EH':assert int(x['sign'])==(r['saved']=='True')
        if m=='H':assert int(x['screen'])=={'yes':1,'no':0,'open':-1}[r['path_at0']]
        if m!='F':assert x['reply_bytes']==r['R']
        else:assert int(x['reply_bytes'])>=int(r['R'])
        assert (int(x['w_ns'])>0)==(m=='E'or(m=='H' and x['screen']=='-1'))
        assert (int(x['screen_ns'])>0)==(m=='H')
        ds[a,n,k][m].append(x)
    local=[]
    for x in rows(data/'local.csv'):
        k=int(x['K']);r=gold[x['name'],k]
        b='yes' if int(x['must_mask']) else 'no' if not int(x['may_mask']) else 'open'
        assert (b=='open' or b==r['path_at0']) and (r['g16_at0']=='open' or r['g16_at0']==b)
        assert (b=='no')==(r['path_at0']=='no')
        assert int(x['screen'])=={'yes':1,'no':0,'open':-1}[r['path_at0']]
        local.append(dict(name=x['name'],K=k,sample=r['sample'],grid=r['g16_at0'],local=b,path=r['path_at0'],actual=r['saved'],saved_bytes=int(r['A'])-int(r['R'])))
    pair=[];ms=[]
    for (a,n,k),m in sorted(ds.items()):
        c=cohort[n,k];r=gold[n,k]
        count=8 if a=='table' and c['sample']=='new' else 4
        assert set(m)==(set('EHFP')if a=='table' else set('EH'))
        assert len(set(z['cuts'] for b in m if b!='F' for z in m[b]))==1
        if a=='table':assert len(set(z['reply_bytes']for z in m['F']))==1
        row=dict(source=a,name=n,K=k,sample=c['sample'],family=c['family'],decision=c['decision'],A=int(c['A']),R=int(c['R']),dispatch=int(m['E'][0]['dispatch_bytes']),F_reply=int(m['F'][0]['reply_bytes'])if 'F'in m else '')
        for b,v in sorted(m.items()):
            assert len(v)==count and [int(o['round'])for o in v]==list(range(1,count+1))
            assert sorted(Counter(z['sequence'].index(b) for z in v).values())==[count//len(m)]*len(m)
            for j in stages:
                row[b+'_'+j]=MD([int(z[j+'_ns']) for z in v])/1e6
            q=st.quantiles([int(z['total_ns'])/1e6 for z in v],n=4,method='inclusive')
            row[b+'_q1']=q[0];row[b+'_q3']=q[2]
        for b in 'FP':
            if b not in m:
                for s in stages+['q1','q3']:row[b+'_'+s]=''
        row['ratio']=row['E_total']/row['H_total']
        row['plan_ratio']=row['E_plan']/row['H_plan']
        row['percent_saved']=100*(1-1/row['ratio'])
        row['rounds']=count
        row['faster_rounds']=sum(int(v['total_ns'])<int(w['total_ns'])for v,w in zip(m['H'],m['E']))
        pair.append(row)
    save(out/'ablation.csv',local);save(out/'paired.csv',pair)
    if not partial:
        assert len({(l['name'],l['K'])for l in local})==len(local)==76
        assert len(pair)==140 and sum(sum(len(v)for v in m.values())for m in ds.values())==2752
    for a in ['table','xes']:
        active=[s for s in pair if s['source']==a and s['sample']=='new']
        groups={'main':active,'conclusive':[s for s in active if s['decision']!='open'],'open':[s for s in active if s['decision']=='open'],'control':[s for s in pair if s['sample']!='new' and s['source']==a]}
        for f in sorted({s['family']for s in active}):
            groups['without_'+f]=[s for s in active if s['family']!=f]
        for order in ['TIME','CASE']:
            groups[order]=[s for s in active if s['name'].endswith(order)]
        for g,v in groups.items():
            if len(v)<2:continue
            q=st.quantiles([r['ratio']for r in v],n=4,method='inclusive')
            d=dict(source=a,group=g,n=len(v),H_faster=sum(s['ratio']>1 for s in v),ratio_q1=q[0],ratio_median=q[1],ratio_q3=q[2],median_pct=MD(s['percent_saved'] for s in v),median_plan_ratio=MD(s['plan_ratio']for s in v),sum_E=sum(s['E_total']for s in v),sum_H=sum(s['H_total']for s in v),sum_R=sum(s['R']for s in v),sum_A=sum(s['A']for s in v),sum_F=sum(s['F_reply']for s in v)if a=='table'else '',sum_dispatch=sum(s['dispatch']for s in v))
            for b in 'EHPF':
                for j in stages:
                    k=b+'_'+j
                    d[k]=MD(s[k] for s in v)if v[0][k]!=''else ''
            d['sum_ratio']=d['sum_E']/d['sum_H']
            if a=='table':
                d['P_faster_H']=sum(s['P_total']<s['H_total']for s in v)
                d['F_faster_P']=sum(s['F_total']<s['P_total']for s in v)
                d['F_extra_median']=MD(100*(s['F_reply']/s['R']-1)for s in v)
                d['P_saving_over_F']=MD(100*(1-s['R']/s['F_reply'])for s in v)
                d['F_more']=sum(s['F_reply']>s['R']for s in v)
            bylog=defaultdict(list)
            for t in v: bylog[t['name'].split('_')[0]].append(t['ratio'])
            est=[MD(z) for z in bylog.values()]
            d.update(E_pct_loading=MD(100*s['E_load']/s['E_total']for s in v),
                med_time_gain_ms=MD(s['E_total']-s['H_total']for s in v),
                log_n=len(bylog),log_median=MD(est),log_H_faster=sum(z>1 for z in est),
                paired_rounds=sum(s['rounds']for s in v),faster_rounds=sum(s['faster_rounds']for s in v),
                all_faster=sum(s['rounds']==s['faster_rounds']for s in v),
                all_slower=sum(s['faster_rounds']==0 for s in v),
                half_faster=sum(s['rounds']==2*s['faster_rounds']for s in v))
            ms.append(d)
            if g in ('main','open','conclusive','control'):print(a,g,*(round(d[h],4)if d[h]!=''else '-' for h in ('n','H_faster','ratio_q1','ratio_median','ratio_q3','median_pct','E_total','H_total','P_total','F_total','sum_E','sum_H','sum_ratio')))
    save(out/'summary.csv',ms)
    print(Counter((s['grid'],s['local'],s['path'])for s in local if s['sample']=='new'))
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--data',type=Path,default=here/'results')
    cli.add_argument('--out',type=Path,required=True)
    a=cli.parse_args();a.out.mkdir(parents=True,exist_ok=True);run(a.data,a.out)
