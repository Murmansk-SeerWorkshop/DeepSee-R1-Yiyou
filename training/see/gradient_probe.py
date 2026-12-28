"""同一正式批上的精度梯度与抽样波动。只求导，绝不向优化器提交。"""
import csv,io,json,os,time
from pathlib import Path
import numpy as np
import torch
from env import D
from watch import atomic
from progress import atomic_text

@torch.no_grad()
def values(model,x,m,bp,half,width):
    out=[]
    with torch.autocast('cuda',enabled=half,dtype=torch.float16):
        for i in range(0,len(x),width):
            lp,v=model(x[i:i+width],m[i:i+width],bp)
            if not torch.isfinite(lp).all() or not torch.isfinite(v).all():
                raise FloatingPointError("non-finite gradient probe input")
            if lp.exp()[~m[i:i+width]].any():
                raise ValueError("illegal probability in gradient probe")
            out.append(v)
    return torch.cat(out)

def gradient(model,data,adv,indices,bp,hp,beta,half,scale):
    x,m,a,old,z=data
    with torch.autocast('cuda',enabled=half,dtype=torch.float16):
        lp,v=model(x[indices],m[indices],bp)
    ratio=(lp.gather(1,a[indices,None]).flatten()-old[indices]).exp()
    clipped=ratio.clamp(1-hp['clip'],1+hp['clip'])
    policy=-torch.minimum(ratio*adv[indices],clipped*adv[indices]).mean()
    value=(v-z[indices]).square().mean()
    entropy=-(lp.exp()*lp).sum(1).mean()
    loss=policy+hp['value']*value-beta*entropy
    params=tuple(model.parameters())
    factor=scale if half else 1.
    grads=torch.autograd.grad(loss*factor,params,allow_unused=True)
    vector=torch.cat([g.reshape(-1) if g is not None else torch.zeros_like(p).reshape(-1)
                      for p,g in zip(params,grads)])
    vector.div_(factor)
    if not torch.isfinite(vector).all():
        # 半精度反传溢出不是模型坏了：和正式更新的 GradScaler 一样减半重来。全精度出现坏数仍报错。
        if half and factor>1:
            print('PROBE_SCALE',factor,'->',factor/2,flush=True)
            return gradient(model,data,adv,indices,bp,hp,beta,half,factor/2)
        raise FloatingPointError('non-finite probe gradient')
    return vector,[float(q.detach()) for q in (policy,value,entropy,loss)]

def examine(model,waves,hp,beta,scale,step):
    rng=np.random.default_rng(405017)
    rows=[]
    chunks=[]
    for wave,(x,m,a,old,_,z) in enumerate(waves):
        for bp in (False,True):
            matches=(x[:,D-1]>0)==bp
            data=tuple(q[matches] for q in (x,m,a,old,z))
            xx,mm,aa,_,zz=data
            if not mm.gather(1,aa[:,None]).all(): raise ValueError('illegal sampled action')
            width=hp['minibatch']
            full=values(model,xx,mm,bp,False,width)
            half=values(model,xx,mm,bp,True,width)
            def standardize(v):
                diff=zz-v
                return (diff-diff.mean())/(diff.std()+1e-6)
            af,ah=standardize(full),standardize(half)
            chunks.append((bp,torch.stack([af,ah,(full-half).square(),(full-zz).square()],1).double()))
            # 两小批在同一对内必须不相交。禁选行不足以抽完八对时只跨对复用。
            if len(xx)>=16*width:
                chosen=rng.permutation(len(xx))[:16*width].reshape(8,2,width)
            else:
                chosen=np.stack([rng.permutation(len(xx))[:2*width].reshape(2,width)
                                 for _ in range(8)])
            for pair,chunk in enumerate(chosen):
                i,j=torch.as_tensor(chunk,device=x.device)
                ref,ref_loss=gradient(model,data,af,i,bp,hp,beta,False,scale)
                same,same_loss=gradient(model,data,ah,i,bp,hp,beta,True,scale)
                other,other_loss=gradient(model,data,af,j,bp,hp,beta,False,scale)
                size=float(ref.norm())
                err=float((same-ref).norm())
                noise=float((other-ref).norm())
                rows.append(dict(wave=wave,bp=bp,pair=pair,group_rows=len(xx),minibatch=width,
                    A=err/size,B=noise/size,ref_norm=size,error_norm=err,sample_norm=noise,
                    full=ref_loss,mixed=same_loss,other=other_loss))
                del ref,same,other
            del data,xx,mm,aa,zz
    def stats(only):
        selected=[r for r in rows if only is None or r['bp']==only]
        a=[r['A'] for r in selected]
        b=[r['B'] for r in selected]
        v=torch.cat([g for bp,g in chunks if only is None or bp==only])
        corr=float(torch.corrcoef(v[:,:2].T)[0,1])
        mse,loss=v[:,2:].mean(0).tolist()
        return dict(pairs=len(a),rows=len(v),A_median=float(np.median(a)),A_max=max(a),
                    B_median=float(np.median(b)),B_max=max(b),advantage_corr=corr,
                    value_mse=mse,value_loss=loss,mse_ratio=mse/loss)
    all_rows=stats(None)
    good=(all_rows['A_median']<=.25*all_rows['B_median'] and all_rows['mse_ratio']<=.01)
    return dict(step=step,seed=405017,scale=scale,beta=beta,value_weight=hp['value'],clip=hp['clip'],
                components=['policy','value','entropy','total'],all=all_rows,battle=stats(False),
                bp=stats(True),pairs=rows,passed=good)

def probe(model,waves,hp,beta,scale,step,run,phase):
    start=time.monotonic()
    was_training=model.training
    model.eval()
    with torch.random.fork_rng():
        report=examine(model,waves,hp,beta,scale,step)
    model.train(was_training)
    rule=run/'gradient-rule.json'
    old=json.loads(rule.read_text()) if rule.exists() else None
    active=old['active'] if old else report['passed']
    now=dict(active=active,passed=report['passed'],step=step)
    report.update(phase=phase,utc=time.time(),active=active,seconds=time.monotonic()-start,
                  pid=os.getpid(),source_step=step if phase=='startup' else step-1)
    print('GRADIENT',json.dumps({k:v for k,v in report.items() if k!='pairs'}),flush=True)
    logfile=run/'gradient.csv'
    buf=io.StringIO()
    keys=['utc','phase','step','source_step','pid','active','passed','seconds',*report['all']]
    writer=csv.DictWriter(buf,fieldnames=keys,extrasaction='ignore')
    if logfile.exists(): buf.write(logfile.read_text())
    else: writer.writeheader()
    writer.writerow({**report,**report['all']})
    for root in ([run,Path(os.environ['RETURN'])] if os.getenv('RETURN') else [run]):
        atomic(root/f"gradient-{phase}-{step:08}-{os.getpid()}.json",report)
        atomic_text(root/'gradient.csv',buf.getvalue())
    atomic(rule,now)
    return report
