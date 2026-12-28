"""公开增量都落回原来的位置，避免给旧注意力增加空 token。"""
import torch
from torch import nn
from torch.nn import functional as F
import schema21 as layout

def require(found,ids,what):
    """编号不在词表里就报出来。显卡上不为此同步；那里的编号已由观察器逐条核过同一份词表。"""
    if ids.is_cuda or torch.compiler.is_compiling() or found.all(): return
    raise ValueError(f'{what}编号不在模型词表里：{sorted(set(ids[~found].tolist()))[:20]}')

class Public(nn.Module):
    def __init__(self,d,sources):
        super().__init__()
        ids,order=torch.tensor(sources).sort()
        self.register_buffer('ids',ids,persistent=False)
        self.register_buffer('order',order,persistent=False)
        self.register_buffer('scales',torch.tensor([9,1,1,1,5,5,32,20,6,65535,65535,65535,1,63.]),persistent=False)
        self.sources=nn.Embedding(len(ids),64,padding_idx=0)
        self.effect=nn.Linear(layout.WIDTH,64,bias=False)
        self.effect_out=nn.Linear(64,d,bias=False)
        self.timers=nn.Linear(45,d,bias=False)
        self.actions=nn.Linear(10,d,bias=False)
        self.last=nn.Linear(55,d,bias=False)
        self.count=nn.Linear(2,d,bias=False)
        self.draft=nn.Linear(1,d,bias=False)
        self.groups=nn.Parameter(torch.zeros(3,d))
        self.bench=nn.Parameter(torch.zeros(d))
        self.uses=nn.Parameter(torch.zeros(d))
        self.register_buffer('last_scale',torch.tensor([1,1,500,500]+[5]*45+[10]*5+[3000]),persistent=False)
        for p in self.parameters():
            nn.init.zeros_(p)

    def rows(self,x):
        r=x[:,layout.ROWS:layout.BOARD].reshape(len(x),layout.LIMIT,layout.WIDTH)
        ids=r[:,:,2].long()+65536*r[:,:,12].long()
        k=torch.searchsorted(self.ids,ids).clamp_max(len(self.ids)-1)
        found=self.ids[k]==ids
        require(found,ids,'来源')
        code=self.sources(torch.where(found,self.order[k],0))
        # 用相同的来源向量区分层数、时间、阵营及上次看见它的队员。
        z=r/self.scales
        z=z.clone()
        z[:,:,2]=0
        z[:,:,12]=0
        z[:,:,5]=r[:,:,5].clamp_min(0).log1p()
        z[:,:,6]=r[:,:,6].asinh()
        facts=F.silu(code+self.effect(z))
        side=r[:,:,1:2]
        grouped=torch.cat((1-side,side),2)*(r[:,:,0:1]>0)
        pooled=grouped.transpose(1,2)@facts
        # 无参数直通支路让全零初值下词表也能在第一步拿到梯度。
        return (self.effect_out(pooled)+F.pad(pooled,(0,self.bench.numel()-64)))/4

    def forward(self,x,team,moves,seen,bags):
        n=len(x)
        timers=x[:,layout.CLOCK:layout.ACTION].reshape(n,2,45)
        action=x[:,layout.ACTION:layout.KNOWN].reshape(n,5,10)
        known=x[:,layout.KNOWN:layout.TOTAL].reshape(n,6,55)
        counted=known[:,:,49:54,None]
        # 逐招非线性发生在聚合前，PP 与招式向量交互，保留旧线性支路。
        skills=team[:,:,48:138].reshape(n,6,5,18)
        fraction=skills[...,2:3]/skills[...,3:4].clamp_min(1/40)
        bench=(F.silu(moves)*fraction).mean(2)*self.bench*(1-team[:,:,3:4])
        enemy=self.last(known/self.last_scale)+(F.silu(seen)*counted).sum(2)*self.uses/5
        board=x[:,layout.BOARD:layout.BOARD+1]
        bp=self.draft(board)+(bags*self.groups).sum(1)*board
        field=bp+self.count(x[:,layout.TOTAL:layout.ROWS]/layout.LIMIT)
        return field[:,None],self.timers(timers/5)+self.rows(x),bench,enemy,self.actions(action)
