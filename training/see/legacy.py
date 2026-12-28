"""第一版原网络。只供 1409 步冻结评测。"""
import torch
from torch import nn
from env import A
D=1088

class Policy(nn.Module):
    def __init__(self):
        super().__init__()
        self.rules=nn.Sequential(nn.Linear(2,16),nn.SiLU())
        self.bp_score=nn.Sequential(nn.Linear(6+128,64),nn.SiLU(),nn.Linear(64,1))
        self.body=nn.Sequential(nn.Linear(D+16,192),nn.SiLU(),nn.Linear(192,128),nn.SiLU())
        self.actor=nn.Linear(128,A)
        self.critic=nn.Linear(128,1)
        self.move=nn.Sequential(nn.Linear(18+128,64),nn.SiLU(),nn.Linear(64,1))
        self.switch=nn.Sequential(nn.Linear(48+128,64),nn.SiLU(),nn.Linear(64,1))

    def forward(self,x,mask):
        public=self.rules(x[:,D:].reshape(len(x),-1,2)).mean(1)
        x=x[:,:D]
        h=self.body(torch.cat((x,public),1))
        team=x[:,128:992].reshape(-1,6,144)
        front=(team*team[:,:,3:4]).sum(1)
        skills=front[:,48:138].reshape(-1,5,18)
        def score(layer,z):
            return layer(torch.cat((z,h[:,None].expand(-1,z.shape[1],-1)),2)).squeeze(-1)
        logits=self.actor(h)
        logits=torch.cat((logits[:,:5]+score(self.move,skills),
                          logits[:,5:11]+score(self.switch,team[:,:,:48]),logits[:,11:]),1)
        bp=score(self.bp_score,x[:,16:88].reshape(-1,12,6))
        logits=torch.where(x[:,D-1:]>0,torch.cat((bp,logits[:,12:]),1),logits)
        return logits.masked_fill(~mask,-1e9).log_softmax(1),self.critic(h).squeeze(1).tanh()

