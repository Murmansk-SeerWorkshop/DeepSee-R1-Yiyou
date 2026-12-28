"""按 tools/look.py 的发牌、禁选、种子、对局和两席口径，复用半小时评测进程。"""
import csv,json
from context_stats import variation
from options_audit import describe
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from contextlib import nullcontext
import numpy as np
import torch
from env import Arena,Pool,HERE
from evaluate import policy,ratio
from rollout import Lane,collect,draft,SELF,COLUMNS

def survey(file,rounds=4,observations=None):
    pool=Pool(); hp=json.loads((HERE/'ppo.json').read_text()); hp['split_forward']=False
    net=policy(file,pool)
    state=torch.load(file,map_location='cpu',weights_only=True)
    rng=np.random.default_rng(20261226); torch.manual_seed(7)
    ids=pool.ids.tolist(); P=len(ids); N=1024; R=rounds
    z={k:np.zeros(P,int) for k in 'carry ban pick lead seen win games leadwin'.split()}
    pair=np.zeros((P,P),int); pw=np.zeros((P,P),int); avail=np.zeros((P,P),int); samples=[]; ends=[]
    paired=[]
    counts=np.zeros(len(COLUMNS),dtype=np.int64)
    with ThreadPoolExecutor(1) as ex, (observations.open('x') if observations else nullcontext()) as out:
      if out:
        hp['observations']=csv.writer(out)
        hp['observations'].writerow(['seed','seat','turn','control','replacement','hp_ratio','action','remaining','active','available','swaps','skills','dispel'])
      if observations:
        roster=observations.with_suffix('.bp.jsonl')
      for r in range(R):
        context=np.zeros((N,2,4,P),bool)
        games_bp=[]
        none=np.zeros(N,int); kinds=np.full(N,SELF)
        (plan,_),_,b=draft(pool,N,rng,net,None,none,kinds,False)
        with Arena(pool,N,8) as e:
          info,both,s=collect([Lane(e,plan,np.arange(9000000+r*N,9000000+(r+1)*N,dtype=np.uint32),none,kinds,hp)],ex,net,None,False)[0]
        counts+=both[info[:,0]==1].sum((0,1))
        for g in range(N):
          t=info[g]
          if t[0]!=1: continue
          ends.append((int(t[2]),int(t[3]),int(t[11])))
          if observations: games_bp.append([])
          for p in (0,1):
            team=b.order[g,p]; w=int(t[2])==p; open_=b.teams[g,p][~b.banned[g,p]]
            z['carry'][b.teams[g,p]]+=1; z['ban'][b.teams[g,p][b.banned[g,p]]]+=1
            z['pick'][team]+=1; z['win'][team]+=w; z['lead'][team[0]]+=1; z['leadwin'][team[0]]+=w
            for col,index in enumerate((b.teams[g,p],open_,team,team[:1])):
                context[g,p,col,index]=True
            if observations:
                games_bp[-1].append(dict(carry=[ids[i] for i in b.teams[g,p]],ban=[ids[i] for i in b.teams[g,p][b.banned[g,p]]],team=[ids[i] for i in team]))
            for j in range(6): z['seen'][team[j]]+=(int(t[15+p])>>j)&1
            pair[np.ix_(team,team)]+=1; pw[np.ix_(team,team)]+=w; avail[np.ix_(open_,open_)]+=1
          if r==0 and g<8:
            samples.append(dict(winner=int(t[2]),rounds=int(t[3]),teams=[[ids[i] for i in b.order[g,p]] for p in (0,1)],
              banned=[[ids[i] for i in b.teams[g,p][b.banned[g,p]]] for p in (0,1)],seen=[int(t[15]),int(t[16])]))
        paired.append(context[info[:,0]==1])
        if observations:
            with roster.open('a' if r else 'x') as f:
                for game in games_bp: print(json.dumps(game),file=f)
    n=N
    games=len(ends)
    cap=sum(e[2] for e in ends)
    stats={k:v.tolist() for k,v in z.items()}
    pets=[]
    for j,i in enumerate(ids):
        entry={k:values[j] for k,values in stats.items() if k!='games'}
        available=entry['carry']-entry['ban']
        pets.append(dict(id=i,name=pool.cfg['pets'][j]['name'],**entry,
            selected=ratio(entry['pick'],available),carried_pick=ratio(entry['pick'],entry['carry']),
            banned=ratio(entry['ban'],entry['carry']),first=ratio(entry['lead'],entry['pick']),
            team_win=ratio(entry['win'],entry['pick'])))
    totals=dict(zip(COLUMNS,counts.tolist()))
    drugs=totals['drug_ctrl']+totals['drug_free']
    healthy=totals['healthy_free_drug']
    return dict(file=file.name,n=games,samples=samples,discard=rounds*n-games,ids=ids,stats=stats,pets=pets,
        counts=totals,options=describe(totals),context=variation(ids,paired) if games else {},cap=ratio(cap,games),drug_per_game=ratio(drugs,2*games),
        free_share=ratio(totals['drug_free'],drugs),healthy_per_game=ratio(healthy,2*games),
        healthy_share=ratio(healthy,drugs),healthy_rate=ratio(healthy,totals['healthy_free_turn']))

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser()
    p.add_argument('file',type=Path)
    p.add_argument('--rounds',type=int,default=4)
    p.add_argument('--observations',type=Path)
    args=p.parse_args()
    print('JSON'+json.dumps(survey(args.file,args.rounds,args.observations),ensure_ascii=False,allow_nan=False))
