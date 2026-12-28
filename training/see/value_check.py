"""以独立发牌批拟合三个公开维度的线性对照，并留存逐局可复核的预测。"""
import csv,io,os,json
from pathlib import Path
import numpy as np
import torch
from env import D
from watch import atomic
from progress import atomic_text
import device
from gradient_probe import values

def health(waves):
    tensors=[]
    for x,m,a,old,v,z in waves:
        bp=x[:,D-1]>0
        err=(v-z).square()
        tensors.append(torch.stack((err.sum(),(bp*err).sum(),bp.sum(),z.new_tensor(len(z)),z.square().sum())))
    total,bs,n,t,zero=torch.stack(tensors).sum(0).tolist()
    return dict(all=total/t,battle=(total-bs)/(t-n),bp=bs/n if n else None,zero=zero/t,
                samples=int(t),bp_rows=int(n))

def trace(lane,info,g,s,keep,target,x,a,v):
    # 决策顺序与实际 BP、提交和结算相同，失败重选只保留成功行。
    ids=g[keep].long()
    idx=ids.cpu().numpy()
    side=s[keep].cpu().numpy()
    y=target[keep].cpu().numpy()
    winner=info[idx,2]
    public=np.concatenate(lane.public_turns,axis=0)[keep.cpu().numpy()]
    t=np.column_stack((lane.seeds[idx],side,winner,y,public,a[keep].cpu().numpy(),v[keep].cpu().numpy()))
    lane.hp['value_trace'].append(t)

@torch.no_grad()
def detail(model,waves,trace_rows,hp):
    raw=np.concatenate(trace_rows,axis=0)
    rerun=[]
    for x,m,a,old,v,z in waves:
        bp=x[:,D-1]>0
        y=torch.empty_like(v)
        for flag in (True,False):
            mask=(bp==flag)
            y[mask]=values(model,x[mask],m[mask],flag,device.tier=='mixed',hp['minibatch'])
        rerun.append(y.cpu().numpy())
    return np.column_stack((raw,np.concatenate(rerun)))

def features(t):
    return torch.stack((torch.ones_like(t[:,4]),t[:,5],t[:,4]/50,t[:,6],t[:,7]),1)

def fit(t):
    t=t[t[:,4]>0]
    return torch.linalg.lstsq(features(t),t[:,3:4]).solution.flatten()

def report(path,rows,coef,phase,step,fit_seeds):
    t=torch.as_tensor(rows,dtype=torch.float64,device=device.DEVICE)
    pred=(features(t)@coef).clamp(-1,1)
    is_bp=t[:,4]==0
    err=(torch.stack((t[:,10],torch.zeros_like(pred),pred,t[:,11]),1)-t[:,3,None]).square()
    def scores(mask):
        part=err[mask]
        if not len(part): return None
        net,zero,linear,replay=part.mean(0).tolist()
        return dict(n=len(part),network=net,zero=zero,simple=linear,replay=replay)
    other=t[:,4]>0
    all_battle=scores(other)
    bp=scores(is_bp)
    del bp['simple']
    turns={}
    for name,flag in [('1-10',t[:,4]<=10),('11-20',(t[:,4]>10)&(t[:,4]<=20)),
                      ('21-30',(t[:,4]>20)&(t[:,4]<=30)),('31+',t[:,4]>30),('all',other)]:
        mask=other&flag
        turns[name]=dict(all=scores(mask),by_delta={str(i):scores(mask&(t[:,5]==i)) for i in range(-6,7)})
    expected=np.where(rows[:,2]<0,0,np.where(rows[:,1]==rows[:,2],1,-1))
    delta=rows[:,10]-rows[:,11]
    result=dict(phase=phase,step=step,battle=all_battle,bp=bp,turns=turns,coef=coef.tolist(),
            source_games=len(np.unique(rows[:,0])),fit_overlap=len(np.intersect1d(rows[:,0],fit_seeds)),
            sign_errors=int(np.sum(rows[:,3]!=expected)),seat_errors=int(np.sum((rows[:,4]>0)&(rows[:,8]!=rows[:,1]))),
            replay_mse=float(np.mean(delta**2)),replay_max=float(np.abs(delta).max()),
            worse_than_simple=all_battle['network']>all_battle['simple'])
    atomic(path/(phase+'.json'),result)
    f=path/(phase+'.csv')
    # BP 不使用线性对照。第 0 回合即为 BP。
    np.savetxt(f,np.column_stack((rows,pred.cpu().numpy())),delimiter=',',
          header='seed,seat,winner,target,round,alive_delta,own_hp,opp_hp,visible_seat,action,value,replay,simple',
          comments='',fmt=['%d']*6+['%.8g','%.8g','%d','%d','%.9g','%.9g','%.9g'])
    print('VALUE_AUDIT',json.dumps({k:v for k,v in result.items() if k!='turns'}),flush=True)

def curve(path,records):
    buf=io.StringIO()
    out=csv.writer(buf)
    out.writerow(['order','wave','bp','rows','value_loss'])
    for j,(wave,bp,n,v) in enumerate(records): out.writerow([j+1,wave,int(bp),n,float(v)])
    atomic_text(path/'update.csv',buf.getvalue())

def independent(actor,rival,pool,envs,hp,worker,rollout,return_data=False):
    rng=np.random.default_rng(81051733)
    with torch.random.fork_rng():
        torch.manual_seed(81051733)
        record=[]
        waves=[]
        for wave in range(2):
            lanes=[]
            for e in envs:
                mix=hp['opponents']
                n=e.n
                kinds=rng.choice([rollout.KINDS.index(k) for k in mix],n,p=list(mix.values()))
                other=np.where(kinds==0,-1,rng.integers(2,size=n))
                (plan,_),drafts,_=rollout.draft(pool,n,rng,actor,rival,other,kinds,True)
                seeds=rng.integers(1,2**31,n,dtype=np.uint32)
                lanes.append(rollout.Lane(e,plan,seeds,other,kinds,dict(hp,value_trace=None if return_data else record,groups=None),drafts))
            results=rollout.collect(lanes,worker,actor,rival,True)
            if return_data:
                waves.append(tuple(torch.cat(z) for z in zip(*(r[0] for r in results))))
            if any(s['discard'] for _,s in results): print('VALUE_FIT_DISCARD',[s['discard'] for _,s in results])
    if return_data: return waves
    rows=np.concatenate(record)
    coef=fit(torch.as_tensor(rows,dtype=torch.float64,device=device.DEVICE))
    return coef,np.unique(rows[:,0]),rows

def audit(run,step,hp,waves,net,checkpoint,actor,rival,pool,envs,worker,rollout,load):
    import copy
    folder=run/'value-audit'
    folder.mkdir(exist_ok=True)
    dest=Path(os.environ['RETURN'])
    anchor=int((run/'value-start').read_text())
    frozen=copy.deepcopy(actor)
    frozen.load_state_dict(load(checkpoint)['model'])
    weights_ok=all(torch.equal(a,b) for a,b in zip(actor.parameters(),frozen.parameters()))
    if step==anchor+1:
        coef,seeds,fit_rows=independent(frozen,rival,pool,envs,hp,worker,rollout)
        atomic(folder/'fit.json',dict(step=step-1,checkpoint=checkpoint.name,actor_matches_checkpoint=weights_ok,
                 games=len(seeds),coefficients=coef.tolist(),seeds=seeds.tolist()))
        np.savetxt(folder/'fit.csv',fit_rows,delimiter=',',header='seed,seat,winner,target,round,alive_delta,own_hp,opp_hp,visible_seat,action,value',comments='',fmt='%.10g')
        curve(folder,hp['value_curve'])
        for phase,m in [('before',frozen),('same_after',net)]:
            rows=detail(m,waves,hp['value_trace'],hp)
            if phase=='same_after':
                rows[:,10]=rows[:,11]
            report(folder,rows,coef,phase,step-1 if phase=='before' else step,seeds)
    else:
        fit_record=json.loads((folder/'fit.json').read_text())
        coef=torch.tensor(fit_record['coefficients'],device=device.DEVICE,dtype=torch.float64)
        seeds=np.asarray(fit_record['seeds'])
        rows=detail(frozen,waves,hp['value_trace'],hp)
        report(folder,rows,coef,'fresh_after',step-1,seeds)
        atomic(folder/'identity.json',dict(checkpoint=checkpoint.name,step=step-1,actor_matches_checkpoint=weights_ok))
    import shutil,tarfile
    for name in ('fit.json','identity.json','before.json','same_after.json','fresh_after.json','update.csv'):
        if (folder/name).exists(): shutil.copyfile(folder/name,dest/('value-'+name))
    if step==anchor+2:
        with tarfile.open(dest/'value-public.tgz.part','w:gz',compresslevel=1) as out:
            for f in folder.glob('*'): out.add(f,arcname=f.name)
        os.replace(dest/'value-public.tgz.part',dest/'value-public.tgz')
