"""四批同种子开局。启动和每半小时共同使用一组公开的输出误差判据。"""
import csv,io,json,os,time
from pathlib import Path
import numpy as np
import torch
import device,rollout
from watch import atomic
from progress import atomic_text

TIERS=('mixed','full')

def write_log(run,summary):
    dest=run/'precision.csv'
    log=io.StringIO()
    fields=['utc','phase','step','pid','selected','mode','rows','finite','illegal',
            'mean_prob','p99_prob','max_prob','prob_excess','mean_value','p99_value','max_value','value_excess']
    w=csv.DictWriter(log,fieldnames=fields,extrasaction='ignore')
    if dest.exists(): log.write(dest.read_text())
    else: w.writeheader()
    for row in summary['tiers']:
        w.writerow({**summary,**row})
    atomic_text(dest,log.getvalue())
    if os.getenv('RETURN'):
        out=Path(os.environ['RETURN'])
        atomic_text(out/'precision.csv',log.getvalue())
        atomic(out/("precision-%s-%08d-%d.json"%(summary['phase'],summary['step'],summary['pid'])),summary)

@torch.no_grad()
def select(model,env,pool,step,phase,run):
    previous=device.tier
    rule=run/'gradient-rule.json'
    gradient=json.loads(rule.read_text()) if rule.exists() else None
    active=bool(gradient and gradient['active'])
    rng=np.random.default_rng(3921)
    frames=[]
    net_training=model.training
    model.eval()
    device.tier='full'
    for j in range(4):
        plan,_=pool.deal(rng,512)
        env.reset(plan,np.arange(750100+j*512,750100+(j+1)*512))
        x=rollout.tensor(env.x.copy())
        m=rollout.tensor(env.mask.copy()).bool()
        reference,value=model(x,m)
        frames.append((x,m,reference.exp(),value))
    rows=[]
    choice=None
    for mode in TIERS:
        device.tier=mode
        errors=[]
        for x,m,ref,rv in frames:
            with device.mixed(torch.float16):
                lp,v=model(x,m)
            p=lp.exp()
            if not torch.isfinite(lp).all() or not torch.isfinite(v).all() or not torch.isfinite(rv).all() or not torch.isfinite(ref).all():
                raise FloatingPointError(f'non-finite output at step {step}, {phase}, {mode}')
            if p[~m].any() or ref[~m].any() or not m.gather(1,p.argmax(1,keepdim=True)).all():
                raise ValueError(f'illegal action probability at step {step}, {phase}, {mode}')
            errors.append(torch.stack(((ref-p).abs().amax(1),(rv-v).abs(),p.masked_fill(m,0).sum(1)),1))
        errors=torch.cat(errors)
        high=errors[:,:2]>.02
        row=dict(mode=mode,rows=len(errors),finite=bool(torch.isfinite(errors).all()),illegal=float(errors[:,2].sum()),
                 mean_prob=float(errors[:,0].mean()),mean_value=float(errors[:,1].mean()),
                 p99_prob=float(torch.quantile(errors[:,0],.99)),p99_value=float(torch.quantile(errors[:,1],.99)),
                 max_prob=float(errors[:,0].max()),max_value=float(errors[:,1].max()),
                 prob_excess=int(high[:,0].sum()),value_excess=int(high[:,1].sum()))
        rows.append(row)
        print('PRECISION',phase,step,json.dumps(row),flush=True)
        quality=(gradient['passed'] if active else
                 row['p99_value']<=.02 and row['value_excess']<=10)
        if choice is None and row['max_prob']<=.02 and (mode=='full' or quality):
            choice=mode
    if choice is None: raise FloatingPointError('invalid full precision reference')
    device.tier=choice
    model.train(net_training)
    summary=dict(phase=phase,step=step,previous=previous,selected=choice,tiers=rows,pid=os.getpid(),
                 utc=time.time(),gradient=gradient,warning=rows[0]['p99_value']>.01)
    print('SELECT_PRECISION',phase,step,choice,'warning',summary['warning'],flush=True)
    write_log(run,summary)
    return choice
