"""固定种子双席评测。逐局 CSV 同时记录丢弃原因，分母仅含结算成功局。"""
import argparse,csv,json,hashlib
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import numpy as np
import torch
from device import CPU,DEVICE,mark,elapsed,mixed
from env import Arena,Pool,HERE
from model import Policy,vocabulary
from rollout import Lane,collect,KINDS,HISTORY,COLUMNS
from version import check_version
from legacy import Policy as First

def policy(file,pool):
    obj=torch.load(file,map_location='cpu',weights_only=True)
    check_version(obj,file)
    net=Policy(obj['shape'],vocabulary(pool,obj['vocab']))
    net.expand(obj['model'])
    return net.to(DEVICE).eval()

def ratio(a,b):
    return a/b if b else None

def summary(rows,pool):
    n=len(rows)
    def wdl(group):
        return [sum(r['result']==k for r in group) for k in (1,0,-1)]
    sums={k:sum(r[k] for r in rows) for k in COLUMNS}
    assert sum(sums[k] for k in ('ctrl_skill','ctrl_swap','drug_ctrl','ctrl_idle'))==sums['controlled']
    pets={}
    for i in pool.ids.tolist():
        roster=[r for r in rows if i in r['team']]
        first=[r for r in roster if r['team'][0]==i]
        seen=[r for r in roster if r['onstage']&(1<<r['team'].index(i))]
        def win(g):
            return ratio(wdl(g)[0],len(g))
        pets[i]=dict(roster=len(roster),first=len(first),first_share=ratio(len(first),n),
                     first_rate=ratio(len(first),len(roster)),win_rate=win(roster),first_win=win(first),
                     appeared=len(seen),appeared_win=win(seen))
    return dict(games=n,wdl=wdl(rows),win_rate=ratio(wdl(rows)[0],n),pets=pets,totals=sums,
        seats=[wdl([r for r in rows if r['seat']==s]) for s in (0,1)],
        per_game={k:ratio(sums[k],n) for k in COLUMNS[:5]},
        cap=ratio(sum(r['cap'] for r in rows),n),swap_rate=ratio(sums['swap'],sums['regular']),
        countered=ratio(sums['countered'],sums['swap']),escape=ratio(sums['escape'],sums['threatened']),
        control={k:ratio(sums[k],sums['controlled']) for k in ('ctrl_skill','ctrl_swap','drug_ctrl','ctrl_idle')},
        cure_when_available=ratio(sums['cure_ctrl'],sums['cure_available']),
        stall={k:ratio(sums[k+'_stall'],sums[k]) for k in ('ahead','other')},
        skip={k:ratio(sums[k+'_skip'],sums[k]) for k in ('ahead','other')})

def match(file,opponent,out,pairs,first,packed=False,split_forward=False):
    pool=Pool()
    hp=json.loads((HERE/'ppo.json').read_text())
    model=policy(file,pool)
    lane_class=Lane
    if packed or split_forward:
        from packed import PackedLane
        lane_class=PackedLane
    hp['split_forward']=split_forward
    legacy=opponent=='v1'
    rival=None
    if legacy:
        obj=torch.load(first,map_location='cpu',weights_only=True)
        print('v1 evaluation only',first,'sha256',hashlib.file_digest(first.open('rb'),'sha256').hexdigest(),
              'original engine',obj['engine_sha256'],'step',obj['step'])
        rival=First()
        rival.load_state_dict(obj['model'])
        rival.to(DEVICE).eval()
    elif opponent not in KINDS:
        rival=policy(opponent,pool)
    kind=HISTORY if rival is not None else KINDS.index(opponent)
    rng=np.random.default_rng(924617)
    torch.manual_seed(61704)
    rows=[]
    stats=[]
    with ThreadPoolExecutor(1) as executor:
        for start in range(0,pairs,1000):
            n=min(pairs-start,1000)
            plan,tiers=pool.deal(rng,n)
            seeds=np.arange(5000100+start,5000100+start+n,dtype=np.uint32)
            with Arena(pool,n) as e:
                for seat in (0,1):
                    lane=lane_class(e,plan,seeds,np.full(n,1-seat),np.full(n,kind),hp)
                    info,counts,s=collect([lane],executor,model,rival,False,legacy)[0]
                    stats.append(s)
                    for j,t in enumerate(info):
                        rows.append(dict(seed=int(seeds[j]),seat=seat,discard=int(t[4]),result=(
                            None if t[0]!=1 else 0 if t[2]<0 else 1 if t[2]==seat else -1),
                            rounds=int(t[3]),cap=int(t[11]),own=int(tiers[j,seat]),opp=int(tiers[j,1-seat]),
                            team=pool.pet_ids[plan[j,seat,:96:16]].tolist(),onstage=int(t[15+seat]),
                            **dict(zip(COLUMNS,counts[j,seat].tolist()))))
    assert len(rows)==2*pairs
    name=file.stem+'-vs-'+Path(opponent).stem
    with (out/(name+'.csv')).open('x') as f:
        writer=csv.DictWriter(f,fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    valid=[r for r in rows if r['result'] is not None]
    record=dict(match=name,all=summary(valid,pool),discard=len(rows)-len(valid),stats=stats)
    for label,fn in [('weak',lambda a,b:a<b),('same',lambda a,b:a==b),('strong',lambda a,b:a>b),
                     ('tier280',lambda a,b:a==280),('low_top',lambda a,b:a==0 and b==310),
                     ('top_low',lambda a,b:a==310 and b==0)]:
        record[label]=summary([r for r in valid if fn(r['own'],r['opp'])],pool)
    with (out/(name+'.json')).open('x') as f:
        json.dump(record,f,ensure_ascii=False,allow_nan=False,indent=2)
    print(name,'wdl',record['all']['wdl'],'seats',record['all']['seats'],'discard',record['discard'],
          'per game',record['all']['per_game'],'control',record['all']['control'],flush=True)

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('file',type=Path)
    ap.add_argument('opponents',nargs='+')
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--pairs',type=int,default=3000)
    ap.add_argument('--first',type=Path,default=HERE.parent/'step-00001409.pt')
    ap.add_argument('--packed',action='store_true')
    ap.add_argument('--split-forward',action='store_true')
    args=ap.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    for opponent in args.opponents:
        match(args.file,opponent,args.out,args.pairs,args.first,args.packed,args.split_forward)
