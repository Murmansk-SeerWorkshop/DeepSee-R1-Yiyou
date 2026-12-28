"""独立价值网络，输入完全取自策略已获的公开观测，梯度没有共享参数。"""
import torch
from torch import nn
from torch.nn import functional as F
from env import D

class Critic(nn.Module):
    def __init__(self):
        super().__init__()
        self.layers=nn.Sequential(nn.Linear(256,896),nn.LayerNorm(896),nn.SiLU(),
                                  nn.Linear(896,896),nn.SiLU(),nn.Linear(896,1),nn.Tanh())
        nn.init.normal_(self.layers[-2].weight,std=.005)
        nn.init.zeros_(self.layers[-2].bias)

    def forward(self,x,bp):
        if bp:
            # BP 独有标记、双方已显示的阵容及限制。
            y=torch.cat((x[:,D-1:D],x[:,:160],x[:,D:D+95]),1)
        else:
            # 未见过的对面精灵保持未知。只按公开亮相与最近目击体力计算已知倒下数。
            foe=x[:,1088:1376].reshape(-1,6,48)[:,:,:8]
            known_dead=((foe[:,:,0]>0)&(foe[:,:,4]<=0)).sum(1).float()
            active=(x[:,3]*5).round().long().clamp(0,5)
            hp=x[:,1473:1479].gather(1,active[:,None])[:,0]
            diff=x[:,15]*6-(6-known_dead)
            ratios=torch.stack((diff/3,known_dead/6,hp,x[:,12],hp-x[:,12],x[:,1473:1479].mean(1)),1)
            y=torch.cat((x[:,D-1:D],ratios,x[:,:128],x[:,1456:1479],foe.flatten(1),x[:,1376:1416]),1)
        return self.layers(F.pad(y,(0,256-y.shape[1]))).flatten().float()

def enable(model):
    if not hasattr(model,'critic'):
        model.critic=Critic().to(model.types.device)

def separate(opt,model,mode):
    if mode=='E':
        value_params=list(model.value.parameters())
        chosen={id(p) for p in value_params}
        opt.param_groups[0]['params']=[p for p in opt.param_groups[0]['params'] if id(p) not in chosen]
        opt.add_param_group(dict(params=value_params,lr=opt.param_groups[0]['lr']*.1))
    if mode=='F':
        enable(model)
        chosen={id(p) for p in model.critic.parameters()}
        opt.param_groups[0]['params']=[p for p in opt.param_groups[0]['params'] if id(p) not in chosen]
        opt.add_param_group(dict(params=model.critic.parameters(),lr=opt.param_groups[0]['lr']))
