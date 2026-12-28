"""每一组独占 Arena。收到执行结果后才把该动作计入轨迹、行为和决策总数。"""
from collections import deque
from time import perf_counter as clock
import numpy as np
import torch
from device import CPU,DEVICE,mark,elapsed,mixed
from env import D
from draft import Draft
import options_audit

AMP=torch.float16
COLUMNS='swap death drug_ctrl drug_free skip ahead_stall ahead other_stall other ahead_skip other_skip regular controlled ctrl_skill ctrl_swap ctrl_idle same_slot ctrl_same countered escape threatened cure_ctrl cure_available healthy_free_drug healthy_free_turn'.split()+options_audit.OPTIONS
SELF,HISTORY,SWITCH,RANDOM,POWER,V1=range(6)
KINDS=['self','history','switch','random','power','v1']

def coach(x,mask,slot,cfg,items):
    row=np.arange(len(x))
    rel=x[:,1456:1468].reshape(-1,6,2)
    danger=rel[row,slot,0]
    hp=x[:,1473:1479]
    weak=hp[row,slot]<cfg['low_hp']
    ctrl=x[:,2]>0
    legal=mask[:,5:11].copy()
    legal[row,slot]=False
    merit=rel[:,:,1]-rel[:,:,0]+hp
    best=np.where(legal,merit,-np.inf).argmax(1)
    safe=rel[row,best,0]<=1
    change=legal.any(1)&((x[:,1]>0)|weak|ctrl|((danger>1)&(rel[row,best,0]<danger)))
    skills=x[:,128:992].reshape(-1,6,144)[row,slot,48:138].reshape(-1,5,18)
    attack=np.where(mask[:,:5],skills[:,:,1]*x[:,1468:1473],-np.inf).argmax(1)
    fallback=np.where(legal.any(1),best+5,17)
    action=np.where(change,best+5,np.where(mask[:,:5].any(1),attack,fallback))
    cure=11+items.index(cfg['heal'])
    return np.where(ctrl&mask[:,cure]&(~safe|~change|weak),cure,action)

def tensor(z):
    # On CPU, clone/copy so reused buffers (e.g. Draft._x) never overwrite prior saved records
    return torch.tensor(z,device=DEVICE) if CPU else torch.as_tensor(z,device=DEVICE)

def sample(lp):
    return (lp-torch.empty_like(lp).exponential_().log()).argmax(1)

def _call_bucketed(model,x,m,bp):
    buckets=getattr(model,'_buckets',None)
    if not buckets:
        return model(x,m,bp) if bp else model(x,m)
    eager=getattr(model,'_orig_mod',None)
    n=len(x)
    if eager is not None and (bp or n<=getattr(model,'_min_bucket',0)):
        return eager(x,m,bp) if bp else eager(x,m)
    cg=bool(getattr(model,'_mark_cudagraph',False))
    if cg:
        torch.compiler.cudagraph_mark_step_begin()
    for b in buckets:
        if n<=b:
            if n==b:
                lp,v=model(x,m,bp) if bp else model(x,m)
                return (lp.clone(),v.clone()) if cg else (lp,v)
            pad=b-n
            xp=torch.cat((x,x[:1].expand(pad,-1)),0)
            mp=torch.cat((m,m[:1].expand(pad,-1)),0)
            lp,v=model(xp,mp,bp) if bp else model(xp,mp)
            return (lp[:n].clone(),v[:n].clone()) if cg else (lp[:n],v[:n])
    return eager(x,m,bp) if (eager is not None and bp) else (eager(x,m) if eager is not None else (model(x,m,bp) if bp else model(x,m)))

@torch.no_grad()
def decide(x,m,kind,model,rival,legacy=False,bp=False,split_forward=False):
    # 只对各自的策略行算网络。策略与价值从不读取 info、隐藏阵容或战果。
    with mixed(AMP):
        if not split_forward:
            lp,v=_call_bucketed(model,x,m,bp)
            ids=np.flatnonzero(kind==HISTORY)
            if len(ids):
                k=tensor(ids)
                z=x[k]
                if legacy:
                    z=torch.cat((z[:,:1088],z[:,D:]),1)
                    with torch.autocast('cuda',enabled=False):
                        lp[k]=rival(z,m[k])[0]
                else:
                    lp[k]=_call_bucketed(rival,z,m[k],bp)[0]
            veterans=np.flatnonzero(kind==V1)
            if len(veterans):
                ii=tensor(veterans)
                old_x=torch.cat((x[ii,:1088],x[ii,D:]),1)
                if bp: old_x[:,1087]=1.
                with torch.autocast('cuda',enabled=False):
                    lp[ii]=rival.v1_policy(old_x,m[ii])[0]
            if bp:
                lp=torch.where(tensor((kind>=SWITCH)&(kind!=V1))[:,None],torch.zeros_like(lp).masked_fill(~m,-1e9),lp)
        else:
            n=len(x)
            self_ids=np.flatnonzero(kind==SELF)
            hist_ids=np.flatnonzero(kind==HISTORY)
            vet_ids=np.flatnonzero(kind==V1)
            if len(self_ids)==n:
                lp,v=_call_bucketed(model,x,m,bp)
            else:
                lp=torch.zeros((n,m.shape[1]),device=x.device,dtype=torch.float32).masked_fill(~m,-1e9)
                v=torch.zeros(n,device=x.device,dtype=torch.float32)
                if len(self_ids):
                    sk=tensor(self_ids)
                    slp,sv=_call_bucketed(model,x[sk],m[sk],bp)
                    lp[sk]=slp
                    v[sk]=sv
                if len(hist_ids):
                    hk=tensor(hist_ids)
                    z=x[hk]
                    if legacy:
                        z=torch.cat((z[:,:1088],z[:,D:]),1)
                        with torch.autocast('cuda',enabled=False):
                            lp[hk]=rival(z,m[hk])[0]
                    else:
                        lp[hk]=_call_bucketed(rival,z,m[hk],bp)[0]
                if len(vet_ids):
                    ii=tensor(vet_ids)
                    old_x=torch.cat((x[ii,:1088],x[ii,D:]),1)
                    if bp: old_x[:,1087]=1.
                    with torch.autocast('cuda',enabled=False):
                        lp[ii]=rival.v1_policy(old_x,m[ii])[0]
                other_mask=(kind!=SELF)&(kind!=HISTORY)&(kind!=V1)
                if other_mask.any():
                    ok=tensor(np.flatnonzero(other_mask))
                    lp[ok]=lp[ok].log_softmax(1)
    a=sample(lp)
    return a,lp.gather(1,a[:,None]).flatten(),v,-(lp.clamp_min(-1e4)*lp.exp()).sum(1)


def open_draft(pool,n,rng,training,games=None):
    """按训练或评测规则发出双方候选。"""
    if training:
        style=pool.rules.styles(rng,n,pool.cfg['bagMix'])
        ladder=np.array([pool.cfg['ladder'][str(i)] for i in pool.ids],float)
        rand_w=pool.rules.curriculum_weights(games)
        teams,levels=pool.rules.draw(rng,n,12,pool.cfg['shuffleRate'],style,ladder,rand_weights=rand_w)
    else:
        teams,levels=pool.rules.draw(rng,n,12,0)
    return Draft(pool,teams,levels)

def finish_draft(pool,rng,board,training):
    """完成九轮禁选后交付出战队。"""
    plan,tiers=pool.deal(rng,board.n,board.order,board.levels,training)
    return board.attach(plan),tiers

def draft(pool,n,rng,model,rival,other,kinds,training,split_forward=False,games=None):
    board=open_draft(pool,n,rng,training,games)
    game=np.repeat(np.arange(n),2)
    side=np.tile(np.arange(2),n)
    kind=np.where(other[game]==side,kinds[game],SELF)
    records=[]
    # 最强的几只在自战里几乎必禁，练不到。这部分对局前三手随机禁，不进更新，选人和对战照练。
    loose=(rng.random(n)<(pool.cfg['looseBanRate'] if training else 0))[game]
    for turn in range(9):
        x,m=board.view()
        if not CPU and getattr(board,'_pinned_x',None) is not None:
            x=board._pinned_x.view(2*n,-1).to(DEVICE,non_blocking=True)
            m=board._pinned_m.view(2*n,-1).to(DEVICE,non_blocking=True)
        else:
            x,m=tensor(x.reshape(2*n,-1)),tensor(m.reshape(2*n,-1))
        a,old,v,h=decide(x,m,kind,model,rival,bp=True,split_forward=split_forward)
        forced=loose&(turn<3)
        if forced.any():
            a=torch.where(tensor(forced),sample(torch.zeros_like(m,dtype=torch.float32).masked_fill(~m,-1e9)),a)
        records.append((x,m,a,old,v,h,tensor(game),tensor(side),tensor((kind==SELF)&~forced)))
        board.commit(a.cpu().numpy().reshape(n,2))
    return finish_draft(pool,rng,board,training),records,board

def behavior(info,a,cure_available,cure,hp_fraction):
    death=info[:,5]>0
    ctrl=(info[:,6]>0)&~death
    healthy=(~ctrl)&(~death)&(hp_fraction>np.float32(.7))
    ahead=info[:,7]>0
    drug=(a>=11)&(a<17)
    same=a==info[:,8]+5
    swap=(a>=5)&(a<11)&~same
    skip=a==17
    delay=(swap|drug|skip)&~death
    return np.column_stack((swap&~death,swap&death,ctrl&drug,~ctrl&drug,skip,
        ahead&delay,ahead&~death,~ahead&delay,~ahead&~death,ahead&skip,~ahead&skip,
        ~death,ctrl,ctrl&(a<5),ctrl&swap,ctrl&(same|skip),same,same&ctrl,
        np.zeros((len(a),3),int),ctrl&(a==cure),ctrl&cure_available,healthy&drug,healthy))

class Lane:
    def __init__(self,env,plan,seeds,other,kinds,hp,records=()):
        self.e=env
        self.plan,self.seeds=plan,seeds
        self.other,self.kinds=other,kinds
        self.hp=hp
        self.counts=np.zeros((env.n,2,len(COLUMNS)),np.int32)
        self.records=list(records)
        if hp.get('groups') is not None:
            self.deltas=[np.zeros(len(r[0]),np.int32) for r in self.records]
        if hp.get('value_trace') is not None:
            self.public_turns=[np.zeros((len(r[0]),5)) for r in self.records]
        self.decisions=sum(len(rec[0]) for rec in records)
        self.max_round=self.retries=self.reassigned=0
        self.seconds=0.
        self.infer_events=[]
        self.forward_rows=0
        self.forecast=None
        self.pending=None

    def advance(self,actions=None):
        t=clock()
        if actions is None:
            self.e.reset(self.plan,self.seeds)
        else:
            self.e.step(actions)
        self.seconds+=clock()-t

    def confirm(self,train):
        now=self.e.info
        self.reassigned+=int((now[:,17]>0).sum())
        if self.pending is None:
            return
        idx,sides,kind,count,record=self.pending
        retry=now[idx,12]>0
        self.retries+=int(retry.sum())
        ok=~retry
        if self.forecast is not None:
            self.forecast.confirm(idx,ok,None)
        self.decisions+=int(ok.sum())
        self.counts[idx[ok],sides[ok]]+=count[ok]
        if train:
            self.records.append((*record,tensor(idx),tensor(sides),tensor(ok&(kind==SELF))))
        for s in (0,1):
            flag=now[idx,13+s]
            self.counts[idx,s,18]+=flag&1
            self.counts[idx,s,19]+=(flag==2)
            self.counts[idx,s,20]+=(flag>=2)
        if self.hp.get('observations') is not None:
            self.hp['observations'].writerows(zip(self.seeds[idx[ok]],sides[ok],*(v[ok] for v in self.public)))
        self.pending=None

    def act(self,model,rival,legacy):
        e=self.e
        idx=np.flatnonzero(e.info[:,0]==0)
        if not len(idx):
            return
        info=e.info[idx]
        self.max_round=max(self.max_round,1+int(info[:,3].max()))
        if self.max_round>e.pool.cfg['rounds']:
            raise RuntimeError('ACTION_AFTER_50')
        sides=info[:,1]
        kind=np.where(self.other[idx]==sides,self.kinds[idx],SELF)
        sf=bool(self.hp.get('split_forward',False))
        if sf:
            self.forward_rows+=int(((kind==SELF)|(kind==HISTORY)|(kind==V1)).sum())
        else:
            self.forward_rows+=len(idx)+int(((kind==HISTORY)|(kind==V1)).sum())
        nr=len(idx)
        full=(nr==e.n)
        begin=mark()
        if not CPU and hasattr(e,'_pinned_x'):
            if full:
                X=e.x
                M=e.mask.astype(bool)
                e._pinned_m_np[:]=M
                x=e._pinned_x.to(DEVICE,non_blocking=True)
                m=e._pinned_m.to(DEVICE,non_blocking=True)
            else:
                np.take(e.x,idx,axis=0,out=e._pinned_x_scratch_np[:nr])
                X=e._pinned_x_scratch_np[:nr]
                M=e.mask[idx].astype(bool)
                e._pinned_m_np[:nr]=M
                x=e._pinned_x_scratch[:nr].to(DEVICE,non_blocking=True)
                m=e._pinned_m[:nr].to(DEVICE,non_blocking=True)
        else:
            X=e.x if full else e.x[idx]
            M=e.mask.astype(bool) if full else e.mask[idx].astype(bool)
            x,m=tensor(X),tensor(M)
        a,old,v,h=decide(x,m,kind,model,rival,legacy,split_forward=sf)
        if not CPU and hasattr(e,'_pinned_a'):
            e._pinned_a[:nr].copy_(a,non_blocking=True)
            torch.cuda.current_stream().synchronize()
            active=e._pinned_a[:nr].numpy().copy()
        else:
            active=a.cpu().numpy().copy()
        end=mark()
        self.infer_events.append((begin,end))
        for k,col in ((RANDOM,9),(POWER,10)):
            active[kind==k]=info[kind==k,col]
        c=kind==SWITCH
        if c.any():
            active[c]=coach(X[c],M[c],info[c,8],self.hp['trainer'],e.pool.items)
        cure=11+e.pool.items.index(self.hp['trainer']['heal'])
        fraction=X[np.arange(len(X)),1473+info[:,8]]
        if self.forecast is not None:self.forecast.act(info,active)
        count=np.column_stack((behavior(info,active,M[:,cure],cure,fraction),options_audit.counts(info,M,active,cure)))
        if self.hp.get('observations') is not None:
            self.public=(info[:,3].copy(),info[:,6].copy(),info[:,5].copy(),fraction,active.copy(),
                info[:,18],info[:,8],M[:,cure],M[:,5:11].astype(int)@(1<<np.arange(6)),
                M[:,:5].astype(int)@(1<<np.arange(5)),info[:,19])
        if self.hp.get('value_trace') is not None:
            self.public_turns.append(np.column_stack((info[:,3]+1,info[:,7],fraction,X[:,12],X[:,7])))
        if self.hp.get('groups') is not None:
            self.deltas.append(info[:,7].copy())
        self.pending=idx,sides,kind,count,(x,m,a,old,v,h)
        actions=np.zeros(e.n,np.int32)
        actions[idx]=active
        return actions

    def finish(self,train):
        info=self.e.info.copy()
        valid=info[:,0]==1
        stats=dict(games=int(valid.sum()),cap=int(info[valid,11].sum()),discard=int((~valid).sum()),decisions=self.decisions,
                   reselect=self.retries,reassigned=self.reassigned,max_round=self.max_round,simulation=self.seconds,
                   discard_seeds={str(k):self.seeds[(~valid)&(info[:,4]==k)].tolist()
                                  for k in np.unique(info[~valid,4])})
        current=(self.other[:,None]!=np.arange(2))&valid[:,None]
        stats['behaviors']=dict(zip(COLUMNS,self.counts[current].sum(0).tolist()))
        stats['player_games']=int(current.sum())
        if not train:
            return info,self.counts,stats
        x,m,a,old,v,h,g,s,keep=[torch.cat(z) for z in zip(*self.records)]
        keep &= tensor(valid)[g]
        if self.forecast is not None:self.forecast.finish(keep,stats)
        winner=tensor(info[:,2])[g]
        target=torch.where(winner<0,0.,torch.where(winner==s,1.,-1.))
        if self.hp.get('value_trace') is not None:
            from value_check import trace
            trace(self,info,g,s,keep,target,x,a,v)
        if self.hp.get('groups') is not None:
            groups=self.hp['groups']
            ids=(g[keep]+len(groups)*self.e.n)*2+s[keep]
            groups.append((ids,tensor(np.concatenate(self.deltas))[keep]))
        stats['entropy']=float(h[keep].mean())
        stats['inference']=elapsed(self.infer_events)
        stats['samples']=int(keep.sum())
        stats['forward_rows']=self.forward_rows
        self.records.clear()
        return tuple(z[keep] for z in (x,m,a,old,v,target)),stats

def collect(lanes,executor,model,rival,train,legacy=False,updates=None):
    """CUDA 线程等待 A 的结果时 B 在模拟。旧轨迹更新分片插在下一组推理之间。"""
    if train:
        for lane in lanes:
            if 'forecast_rows' in lane.hp:
                from forecast233 import Trace
                lane.forecast=Trace(lane)
    pending=deque((lane,executor.submit(lane.advance)) for lane in lanes)
    while pending:
        lane,done=pending.popleft()
        done.result()
        lane.confirm(train)
        actions=lane.act(model,rival,legacy)
        if actions is not None:
            pending.append((lane,executor.submit(lane.advance,actions)))
        if updates is not None:
            next(updates,None)
    if updates is not None:
        for _ in updates:
            pass
    return [lane.finish(train) for lane in lanes]
