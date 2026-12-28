"""一组环境复用一份固定页缓冲。整轮一次上传，动作回传期间计算规则方的动作。"""
import numpy as np
import torch
import rollout as r
import tracing as tr
from device import CPU,DEVICE,mark,mixed
from env import D,A

class PackedLane(r.Lane):
    def __init__(self,*args,**kwargs):
        super().__init__(*args,**kwargs)
        self.meta=[]
        e=self.e
        self.cols=e.x.shape[1]
        self.host=torch.empty((e.n,self.cols+A+1),dtype=torch.float32,pin_memory=not CPU)
        self.reply=torch.empty(e.n,dtype=torch.long,pin_memory=not CPU)
        self.done=None if CPU else torch.cuda.Event()
        self.updates=None

    def retain(self,record,idx,sides,keep):
        self.meta.append(np.stack((idx,sides,keep),1))
        self.records.append(record)

    def finish(self,train):
        if train and self.meta:
            # 已由提交结果确认的标签只打包一次。补位、无效重选和两席标签与输入按原顺序对应。
            labels=r.tensor(np.concatenate(self.meta))
            sizes=list(map(len,self.meta))
            index=len(self.records)-len(sizes)
            for i,z in enumerate(labels.split(sizes)):
                k=i+index
                self.records[k]=(*self.records[k],z[:,0],z[:,1],z[:,2].bool())
            self.meta.clear()
        return super().finish(train)

    @torch.no_grad()
    def infer(self,n,current,historical,model,rival,legacy):
        with tr.span('upload'):
            data=self.host[:n].to(DEVICE,non_blocking=True,copy=True)
            x=data[:,:self.cols]
            m=data[:,self.cols:-1].bool()
            order=data[:current+historical,-1].long()
        with mixed(r.AMP):
            with tr.span('actor'):
                if self.hp.get('split_forward'):
                    lp=torch.zeros(n,A,device=DEVICE)
                    v=torch.zeros(n,device=DEVICE)
                    if current:
                        k=order[:current]
                        lp[k],v[k]=model(x[k],m[k])
                    self.forward_rows+=current
                else:
                    lp,v=model(x,m)
                    self.forward_rows+=n
            if historical:
                with tr.span('history_input'):
                    k=order[current:]
                    z=x[k]
                with tr.span('history_forward'):
                    if legacy:
                        z=torch.cat((z[:,:1088],z[:,D:]),1)
                        with torch.autocast('cuda',enabled=False):
                            lp[k]=rival(z,m[k])[0]
                    else:
                        lp[k]=rival(z,m[k])[0]
                    self.forward_rows+=historical
        with tr.span('sample'):
            a=r.sample(lp)
            record=x,m,a,lp.gather(1,a[:,None]).flatten(),v,-(lp*lp.exp()).sum(1)
            self.reply[:n].copy_(a,non_blocking=True)
            if self.done is not None: self.done.record()
        return record

    def act(self,model,rival,legacy):
        e=self.e
        with tr.span('numpy_input'):
            idx=np.flatnonzero(e.info[:,0]==0)
            n=len(idx)
            if not n: return
            info=e.info[idx]
            self.max_round=max(self.max_round,1+int(info[:,3].max()))
            if self.max_round>e.pool.cfg['rounds']: raise RuntimeError('ACTION_AFTER_50')
            sides=info[:,1]
            kind=np.where(self.other[idx]==sides,self.kinds[idx],r.SELF)
            data=self.host[:n].numpy()
            data[:,:self.cols]=e.x[idx]
            data[:,self.cols:-1]=e.mask[idx]
            data[:,-1]=0
        with tr.span('history_group'):
            main=np.flatnonzero(kind==r.SELF)
            hist=np.flatnonzero(kind==r.HISTORY)
            data[:len(main),-1]=main
            data[len(main):len(main)+len(hist),-1]=hist
        begin=mark()
        record=self.infer(n,len(main),len(hist),model,rival,legacy)
        end=mark()
        self.infer_events.append((begin,end))
        with tr.span('postprocess'):
            c=kind==r.SWITCH
            if c.any():
                rule=r.coach(e.x[idx[c]],e.mask[idx[c]].astype(bool),info[c,8],self.hp['trainer'],e.pool.items)
            cure=11+e.pool.items.index(self.hp['trainer']['heal'])
        if self.updates is not None:
            with tr.span('ppo'):
                next(self.updates,None)
        with tr.span('action_readback'):
            if self.done is not None: self.done.synchronize()
            active=self.reply[:n].numpy()
        with tr.span('postprocess'):
            for k,col in ((r.RANDOM,9),(r.POWER,10)):
                active[kind==k]=info[kind==k,col]
            if c.any(): active[c]=rule
            fraction=e.x[idx,1473+info[:,8]]
            M=e.mask[idx].astype(bool)
            count=np.column_stack((r.behavior(info,active,M[:,cure],cure,fraction),
                r.options_audit.counts(info,M,active,cure)))
            if self.hp.get('observations') is not None:
                self.public=(info[:,3].copy(),info[:,6].copy(),info[:,5].copy(),fraction,active.copy(),
                   info[:,18],info[:,8],M[:,cure],M[:,5:11].astype(int)@(1<<np.arange(6)),
                   M[:,:5].astype(int)@(1<<np.arange(5)),info[:,19])
            self.pending=idx,sides,kind,count,record
            actions=np.zeros(e.n,np.int32)
            actions[idx]=active
            return actions
