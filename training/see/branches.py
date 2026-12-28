"""按对局分组，在正常训练入口比较跨局泛化。"""
from pathlib import Path
import json,os
import numpy as np
import torch
import device
from env import D
from watch import atomic

def layout(data,ids,hp):
    x,m,a,old,v,z=data
    method=hp['method']
    keep=torch.ones_like(z,dtype=torch.bool)
    gae=z-v
    if method in ('B','C','E'):
        # 独立的顺序，不影响动作采样和训练小批次随机流。
        rng=torch.Generator(device=x.device).manual_seed(2026122600+hp['wave']+2*hp['step'])
        perm=torch.randperm(len(z),generator=rng,device=x.device)
        order=perm[ids[perm].argsort(stable=True)]
        sorted_ids=ids[order]
        chosen=torch.ones_like(keep)
        chosen[4:]=sorted_ids[4:]!=sorted_ids[:-4]
        keep[order]=chosen
    if method=='C':
        # 每个席位从 BP 到终局排列。最后的 bootstrapping 值为 0。
        order=ids.argsort(stable=True)
        key=ids[order]
        val=v[order]
        delta=z[order]-val
        delta[:-1]=torch.where(key[:-1]==key[1:],val[1:]-val[:-1],delta[:-1])
        width=1
        while width<256 and width<len(key):
            delta[:-width]=delta[:-width]+(.95**width)*torch.where(
                key[:-width]==key[width:],delta[width:],0.)
            width*=2
        gae[order]=delta
    return keep,gae

def batches(game,width,grouped):
    if not grouped:
        return torch.randperm(len(game),device=game.device).split(width)
    # 每一阶段每局只进一个小批。按累计行数接近目标处切开。
    _,labels,n=torch.unique(game,return_inverse=True,return_counts=True)
    perm=torch.randperm(len(n),device=game.device)
    rank=perm.argsort()
    sort=rank[labels].argsort(stable=True)
    sizes=n[perm].cpu().numpy()
    ends=sizes.cumsum()
    cuts=np.arange(width,ends[-1],width)
    at=np.searchsorted(ends,cuts)
    left=ends[np.maximum(at-1,0)]
    nearest=np.where((at>0)&((cuts-left)<(ends[at]-cuts)),left,ends[at])
    offsets=np.unique(np.r_[0,nearest,ends[-1]])
    return sort.split(np.diff(offsets).tolist())

def summary(waves,groups,coef):
    parts=[]
    for (x,m,a,old,v,z),(_,delta) in zip(waves,groups):
        row=torch.arange(len(x),device=x.device)
        hp=x[row,1473+(x[:,3]*5).round().long().clamp(0,5)]
        pred=coef[0]+coef[1]*delta+coef[2]*(x[:,0]+.02)+coef[3]*hp+coef[4]*x[:,12]
        battle=x[:,D-1]==0
        parts.append(torch.stack((((pred.clamp(-1,1)-z).square()*battle).sum(),(z.square()*battle).sum(),battle.sum())))
    e,zero,n=torch.stack(parts).sum(0).tolist()
    return dict(simple=e/n,battle_zero=zero/n,battle_rows=int(n))

@torch.no_grad()
def gain(net,waves):
    results=[]
    for x,m,a,old,v,z in waves:
        bp=x[:,D-1]>0
        for flag in (False,True):
            ix=torch.where(bp==flag)[0]
            adv=z[ix]-v[ix]
            adv=(adv-adv.mean())/(adv.std()+1e-6)
            with device.mixed(torch.float16):
                logp=torch.cat([net(x[k],m[k],flag)[0].gather(1,a[k,None]).flatten() for k in ix.split(512)])
            ratio=(logp-old[ix]).exp()
            improvement=torch.minimum(ratio*adv,ratio.clamp(.8,1.2)*adv)-adv
            results.append((flag,len(ix),float(improvement.sum())))
    return {label:sum(r[2] for r in results if flag is None or r[0]==flag)/sum(
        r[1] for r in results if flag is None or r[0]==flag) for label,flag in [('all',None),('battle',False),('bp',True)]}

def compare(net,actor,rival,pool,envs,hp,worker,rollout,waves,run):
    import value_check
    fresh=value_check.independent(actor,rival,pool,envs,hp,worker,rollout,return_data=True)
    report=dict(source=hp['step'],same=gain(net,waves),fresh=gain(net,fresh))
    print('POLICY_GAIN',report,flush=True)
    atomic(run/'gain.json',report)
    if os.getenv('RETURN'): atomic(Path(os.environ['RETURN'])/'policy-gain.json',report)
