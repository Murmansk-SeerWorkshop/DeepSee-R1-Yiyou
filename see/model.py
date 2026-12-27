"""公开对局序列。己方与敌方共用物种、技能词表，0 为未知。"""
import torch
from torch import nn
from torch.nn import functional as F
from env import D
from features21 import Public,require
from schema21 import BOARD
import device

def vocabulary(pool,previous=None):
    prev=previous or {}
    def append(key,items):
        old=list(prev.get(key,[0]))
        return old+sorted(set(map(int,items))-set(old))
    return dict(pets=append('pets',pool.known_pets),moves=append('moves',pool.move_ids),
                sources=append('sources',pool.source_ids))

class Block(nn.Module):
    def __init__(self,d,heads):
        super().__init__()
        self.heads=heads
        self.qkv=nn.Sequential(nn.LayerNorm(d),nn.Linear(d,3*d))
        self.proj=nn.Linear(d,d)
        self.mlp=nn.Sequential(nn.LayerNorm(d),nn.Linear(d,4*d),nn.GELU(),nn.Linear(4*d,d))

    def forward(self,x):
        n,t,d=x.shape
        q,k,v=self.qkv(x).view(n,t,3,self.heads,d//self.heads).permute(2,0,3,1,4).unbind()
        h=F.scaled_dot_product_attention(q,k,v).transpose(1,2).reshape(n,t,d)
        x=x+self.proj(h)
        return x+self.mlp(x)

class Policy(nn.Module):
    def __init__(self,shape,vocab):
        super().__init__()
        d,layers,heads=shape
        self.vocab=vocab
        for name in ("pets","moves"):
            items=vocab[name]
            lookup=torch.zeros(max(items)+1,dtype=torch.long)
            lookup[items]=torch.arange(len(items))
            self.register_buffer(name+'_ids',lookup,persistent=False)
            self.add_module(name,nn.Embedding(len(items),d,padding_idx=0))
        self.own=nn.Linear(51,d)
        self.enemy=nn.Linear(8,d)
        self.move=nn.Linear(18,d)
        self.shown=nn.Linear(8,d)
        self.matchup=nn.Linear(1,d)
        self.field=nn.Linear(100,d)
        self.status=nn.Linear(51,d)
        self.drug=nn.Linear(1,d)
        self.types=nn.Parameter(torch.randn(1,26,d)*.08)
        self.encoder=nn.Sequential(*(Block(d,heads) for _ in range(layers)),nn.LayerNorm(d))
        self.score=nn.Sequential(nn.Linear(d,d//2),nn.SiLU(),nn.Linear(d//2,1))
        self.value=nn.Sequential(nn.Linear(d,d//2),nn.SiLU(),nn.Linear(d//2,1),nn.Tanh())
        self.bp=nn.Linear(6,d)
        self.rules=nn.Sequential(nn.Linear(2,16),nn.SiLU(),nn.Linear(16,d))
        nn.init.normal_(self.score[-1].weight,std=.01)
        self.public=Public(d,vocab["sources"])

    def embed(self,v,table,emb,scale):
        ids=(v*scale).round().long()
        rows=table[torch.where((ids>=0)&(ids<len(table)),ids,0)]
        require((rows>0)|(ids==0),ids,'精灵' if emb is self.pets else '招式')
        return emb(rows)

    def encode(self,x):
        if device.tier=='encoder32':
            with torch.autocast('cuda',enabled=False):
                return self.encoder(x.float())
        return self.encoder(x)

    def fixed(self,x):
        team=x[:,128:992].reshape(-1,6,144)
        skills=team[:,:,48:138].reshape(-1,6,5,18)
        fixed=F.pad(team[:,:,:48].clone(),(0,3))
        fixed[:,:,3:7]=0
        base=skills.clone()
        base[...,1:5]=0
        return (self.own(fixed),self.move(base)+self.embed(skills[...,0],self.moves_ids,self.moves,40000),
                self.embed(team[:,:,0],self.pets_ids,self.pets,5000),team)

    def forward(self,x,mask,bp=False,cache=None,policy_rows=None):
        rules=self.rules[2](self.rules[1](self.rules[0](x[:,D:].reshape(len(x),-1,2))).mean(1,keepdim=True))
        if bp:
            z=x[:,16:160].reshape(-1,24,6)
            pets=self.bp(z)+self.embed(z[:,:,0],self.pets_ids,self.pets,5000)
            tokens=torch.cat((rules,self.field(F.pad(x[:,:3],(0,97)))[:,None],pets),1)
            h=self.encode(tokens+self.types)
            logits=F.pad(self.score(h[:,2:14]).squeeze(-1),(0,6))
        else:
            team=x[:,128:992].reshape(-1,6,144)
            foe=x[:,1088:1376].reshape(-1,6,48)
            skills=team[:,:,48:138].reshape(-1,6,5,18)
            used=foe[:,:,8:].reshape(-1,6,5,8)
            context=torch.cat((x[:,1456:1468].reshape(-1,6,2),x[:,1473:1479,None]),2)
            if cache is None:
                moves=self.move(skills)+self.embed(skills[...,0],self.moves_ids,self.moves,40000)
                own=self.own(torch.cat((team[:,:,:48],context),2))
                identity=self.embed(team[:,:,0],self.pets_ids,self.pets,5000)
            else:
                base,known,identity,prev=cache
                old=prev[:,:,48:138].reshape(-1,6,5,18)
                same=(skills[...,0]==old[...,0])&(skills[...,5:]==old[...,5:]).all(-1)
                stable=(team[:,:,:3]==prev[:,:,:3]).all(-1)&(team[:,:,7:48]==prev[:,:,7:48]).all(-1)
                moves=known+F.linear(skills[...,1:5],self.move.weight[:,1:5])
                own=base+F.linear(team[:,:,3:7],self.own.weight[:,3:7])+F.linear(context,self.own.weight[:,48:])
                if not same.all():
                    changed=skills[~same]
                    moves[~same]=self.move(changed)+self.embed(changed[:,0],self.moves_ids,self.moves,40000)
                if not stable.all():
                    own[~stable]=self.own(torch.cat((team[:,:,:48],context),2)[~stable])
                    identity=identity.clone()
                    identity[~stable]=self.embed(team[:,:,0][~stable],self.pets_ids,self.pets,5000)
            seen=self.shown(used)+self.embed(used[...,0],self.moves_ids,self.moves,40000)
            own=own+moves.mean(2)
            enemy=self.enemy(foe[:,:,:8])+(seen*(used[...,0:1]>0)).sum(2)/5
            ids=x[:,BOARD+1:BOARD+19]
            bag=self.embed(ids,self.pets_ids,self.pets,1)
            bags=torch.stack([v.mean(1) for v in bag.split((3,3,12),1)],1)
            df,ds,do,de,da=self.public(x,team,moves,seen,bags)
            own=own+do
            enemy=enemy+de
            pets=torch.cat((own+identity,enemy+self.embed(foe[:,:,0],self.pets_ids,self.pets,5000)),1)
            active=(moves*team[:,:,3,None,None]).sum(1)+self.matchup(x[:,1468:1473,None])
            status=self.status(torch.cat((x[:,20:32].reshape(-1,2,6),x[:,32:122].reshape(-1,2,45)),2))
            field=self.field(torch.cat((x[:,:20],x[:,1376:1456]),1))[:,None]+rules
            tokens=torch.cat((field+df,status+ds,pets,active+da,self.drug(x[:,122:128,None])),1)
            h=self.encode(tokens+self.types)
            choices=torch.cat((h[:,15:20],h[:,3:9],h[:,20:26],h[:,:1]),1)
            if policy_rows is not None:
                choices=choices[policy_rows]
                mask=mask[policy_rows]
            logits=self.score(choices).squeeze(-1)
        val=self.critic(x,bp) if hasattr(self,'critic') else self.value(h[:,0]).float().squeeze(1)
        return logits.float().masked_fill(~mask,-1e9).log_softmax(1),val

    def expand(self,state):
        result={}
        if 'public.sources.weight' not in state:
            result.update({'public.'+k:torch.zeros_like(t) for k,t in self.public.state_dict().items()})
        for k,t in state.items():
            if k in ('pets.weight','moves.weight','public.sources.weight'):
                t=torch.cat((t,torch.zeros_like(self.state_dict()[k][len(t):],device=t.device)),0)
            result[k]=t
        if 'critic.layers.0.weight' in result and not hasattr(self,'critic'):
            from critic import enable
            enable(self)
        if hasattr(self,'critic') and 'critic.layers.0.weight' not in result:
            result.update({'critic.'+k:t for k,t in self.critic.state_dict().items()})
        self.load_state_dict(result)
