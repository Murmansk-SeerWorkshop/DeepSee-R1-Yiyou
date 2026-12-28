"""同手预测。标签只在回合结算后生成，推理只看此刻已经公开的输入。"""
import os
import numpy as np
import torch
from torch import nn
from torch.nn import functional as F
from schema21 import BOARD

def screen(scores,ids,bans,live,known_ids,known_hp):
    """按同一手的公开名单排除禁选、场上和已公开的阵亡者，保留原始格位。"""
    dead=known_ids.masked_fill(known_hp>0,0)
    excluded=torch.cat((bans,dead,live[:,None]),1)
    illegal=ids.le(0)|(ids[:,:,None]==excluded[:,None,:]).any(2)
    return scores.masked_fill(illegal,-torch.inf)

def public_slots(scores,x):
    ids=x[:,BOARD+7:BOARD+19].long()
    bans=x[:,BOARD+4:BOARD+7].long()
    live=(x[:,9]*5000).round().long()
    known=x[:,1088:1376].reshape(-1,6,48)
    return screen(scores,ids,bans,live,(known[:,:,0]*5000).round().long(),known[:,:,4])

class Forecast(nn.Module):
    def __init__(self,d):
        super().__init__()
        self.kind=nn.Linear(d,4)
        self.query=nn.Linear(d,d,bias=False)

    def forward(self,features,share=1.):
        field,bag,public=features
        def gate(t):
            t=t.float()
            return t.detach()+(t-t.detach())*share
        field=gate(field)
        logits=(self.query(field)[:,None]*gate(bag)).sum(-1)/(field.shape[-1]**.5)
        return self.kind(field),public_slots(logits,public)

    @torch.inference_mode()
    def predict(self,features):
        kinds,slots=self(features)
        # 没有公开可换目标时，返回全零的条件概率。调用方只列出非零结果。
        empty=slots.isneginf().all(1,keepdim=True)
        scores=slots.masked_fill(empty,0.).softmax(1).masked_fill(empty,0.)
        return kinds.softmax(1),scores

def configure(hp,net,opt,state,saved):
    flag=os.environ.get('SEER_FORECAST','0')
    if flag=='0':return
    if flag!='1':raise ValueError('SEER_FORECAST 只接受 0 或 1')
    if not (hp['joint'] and hp['method']=='C' and hp['waves']==1 and hp['precision']!='float16'):
        raise ValueError('同手预测要求联合 GAE、C 方法、单波、BF16 或 FP32')
    with torch.random.fork_rng(devices=[]):
        head=Forecast(state['shape'][0]).to(next(net.parameters()).device)
    optimizer=torch.optim.AdamW(head.parameters(),lr=hp['lr'],weight_decay=0.,fused=(next(net.parameters()).device.type=='cuda'))
    if saved is not None:
        head.load_state_dict(saved['head'])
        optimizer.load_state_dict(saved['optimizer'])
    origin=state['step'] if saved is None else saved['origin']
    hp['forecaster']=opt.forecaster=(head,optimizer,origin)
    print('同手预测','新建' if saved is None else '恢复','起始步',origin,'当前步',state['step'],flush=True)

def export(opt,full):
    if not hasattr(opt,'forecaster'):return {}
    head,optimizer,origin=opt.forecaster
    result=dict(head=head.state_dict())
    if full:result.update(optimizer=optimizer.state_dict(),origin=origin)
    return {'forecast233':result}

def prepare(hp):
    head,optimizer,origin=hp['forecaster']
    step=hp['step']-origin
    warmup,detach=10,2
    optimizer.param_groups[0]['lr']=hp['lr']*(.1+.9*min(1.,step/warmup))
    share=max(0.,min(1.,(step+1-detach)/(warmup-detach)))
    optimizer.zero_grad(set_to_none=True)
    return head,share

def terms(outputs,labels,hp):
    classes,slots=outputs
    def loss(logits,y):
        return F.cross_entropy(logits,y,ignore_index=-1,reduction='sum'),(y>=0).sum()
    # 非换人行无条件目标，先消除全为负无穷的空支持集，再交给 ignore_index。
    target=labels[:,1]
    hidden=slots.gather(1,target.clamp_min(0)[:,None]).flatten().isneginf()
    invalid=(labels[:,0]==1)&((target<0)|hidden)
    hp['forecast_rejected'].append(invalid.sum())
    target=target.masked_fill(invalid,-1)
    slots=slots.masked_fill(target[:,None]<0,0.)
    return loss(classes,labels[:,0]),loss(slots,target)

def auxiliary(features,labels,hp):
    head,share=prepare(hp)
    (a,n),(b,m)=terms(head(features,share),labels,hp)
    value=.03*(a/n.clamp_min(1)+b/m.clamp_min(1))
    hp['forecast_losses'].append(value.detach())
    return value

def step_head(hp,strict=False):
    head,optimizer,_=hp['forecaster']
    torch.nn.utils.clip_grad_norm_(head.parameters(),hp['gradNorm'],error_if_nonfinite=strict)
    optimizer.step()

class Trace:
    def __init__(self,lane):
        self.lane=lane
        self.bp=sum(len(r[0]) for r in lane.records)
        self.meta=[]

    def act(self,info,actions):
        self.pending=(info[:,[1,3,5,8]].copy(),actions.copy())

    def confirm(self,idx,ok,pos):
        frame,act=self.pending
        side,turn,death,active=frame.T
        swap=(act>=5)&(act<11)&(act!=5+active)
        kind=np.select([act<5,swap,(act>=11)&(act<17)],[0,1,2],3)
        all_rows=np.column_stack((idx,side,turn,ok&(death==0),kind,act))
        self.meta.append((all_rows,all_rows if pos is None else all_rows[pos]))

    def finish(self,keep,stats):
        lane=self.lane
        table=np.concatenate([a for a,_ in self.meta])
        records=np.concatenate([b for _,b in self.meta])
        if len(keep)!=self.bp+len(records):raise ValueError('训练行与预测标签错位')
        g,s,t,normal,cls,a=table.T
        truth=np.full((lane.e.n,lane.e.pool.cfg['rounds']+1,2,2),-1,np.int64)
        ix=np.flatnonzero(normal)
        truth[g[ix],t[ix],s[ix],0]=cls[ix]
        ix=np.flatnonzero(normal&(cls==1))
        target=lane.e.pool.pet_ids[lane.plan[g[ix],s[ix],16*(a[ix]-5)]]
        match=lane.plan[g[ix],1-s[ix],-12:]==target[:,None]
        # 形态换号或背包不能唯一定位时，仍保留主动换人这一类。
        truth[g[ix],t[ix],s[ix],1]=np.where(match.sum(1)==1,match.argmax(1),-1)
        labels=np.full((len(keep),2),-1,np.int64)
        ix=np.flatnonzero(records[:,3])
        g,s,t=records[ix,:3].T
        labels[self.bp+ix]=truth[g,t,1-s]
        take=keep.cpu().numpy()
        sides=np.r_[np.full(self.bp,-1),records[:,1]][take]
        labels=labels[take]
        lane.hp['forecast_rows'].append(torch.as_tensor(labels,device=keep.device))
        stats['forecast233']=dict(pairs=[int(((sides==side)&(labels[:,0]>=0)).sum()) for side in (0,1)],
                                  targets=int((labels[:,1]>=0).sum()))
