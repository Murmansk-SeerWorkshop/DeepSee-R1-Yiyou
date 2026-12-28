"""先制预告审计。用法：preview32.py <局数> <种子>；看过后 preview32.py learn nodes-*.json 把实测结果写回 ids.json。
preview32.py hunt <局数> <种子>：专找稀有节点。
在引擎真正的先手时点前后各看一眼：
 p1＝选招时给模型的预告；p2＝真到先手时点、用双方实际选的招再空跑一遍；实际＝引擎自己算完的值。
 p2 必须全等于实际（空跑和引擎是同一条路）；选招后局面没变的决策 p1 也必须全等。"""
import collections
import json
import sys
import numpy as np
import lab32
from env import Pool

KINDS=dict(全场存=1,在场存=2,魂印存=4,规则票=8,监听=16,**dict.fromkeys('血 面板 印记 盾罩 招 能力 异常 杂 管线 随机 事件'.split(),64))
KINDS['回合失效号']=32
SKIP=256 # 不空跑
CHOICE=128 # 要看自己选了哪招
def mask(writes):
    out=0
    for w in writes:
        kind=w.split('#')[0].split(' ')[0]
        out|=32 if kind.startswith('桶') else KINDS.get(kind,SKIP) # SKIP：空跑还原不了
    return out

def learn(*files,least=100):
    """把实测的节点合进 ids.json，和以前量到的取并集。跑得少的不信，按全都会动（255）处理。"""
    path=lab32.HERE/'ids.json'; ids=json.loads(path.read_text())
    total=ids.setdefault('measured',{})
    for f in files:
        for k,v in json.loads(open(f).read()).items():
            if k[0] in 'PR': # 空跑的只用来补掩码
                k=k[1:] if k[0]=='P' else 'r'+k[1:]
                if k in total: total[k]['mask']|=mask(v['writes'])
                continue
            e=total.setdefault(k,dict(runs=0,first=0,linked=0,choice=0,random=0,mask=0))
            for x in ('runs','first','linked','choice'): e[x]+=v.get(x,0)
            kinds={w.split('#')[0] for w in v['writes']}
            e['mask']|=mask(v['writes']); e['random']+='随机' in kinds
            # 登记先手节点、消回合，也会左右先制
            e['linked']+='回合失效号' in kinds or any(w[0]=='桶' and w[3:]=='5' for w in kinds)
    first,start,odd=[],[],{}
    for k,v in sorted(total.items()):
        few=v['runs']<least; m=v['mask']|(CHOICE if v['choice'] else 0)
        if few: m|=255
        if k[0]!='r':
            if not v['first'] and v['random']: m=SKIP # 自己不改先制、又要掷随机
            elif m&SKIP and v['first']: odd[k]=v
            first.append([*map(int,k.split()),SKIP if m&SKIP else m&~CHOICE]); continue
        if not v['first'] and (not v['linked'] or not few and not m): m=SKIP # 与先制无关
        elif m&SKIP: print('回合开始节点还原不了，不跑，会少算它',k,v)
        start.append([*map(int,k[1:].split()),SKIP if m&SKIP else m|127]) # 要跑的就全存全还原，偶尔才写的也不会漏
    if odd: raise RuntimeError(f'这些节点既改先制、又改了空跑还原不了的东西 {odd}')
    for name,v in (('first',first),('start',start)): # 没再量到的旧结果留着
        new={tuple(x[:2]) for x in v}; ids[name]=sorted(v+[x for x in ids[name] if tuple(x[:2]) not in new])
    path.write_text(json.dumps(ids)+'\n')
    for name,v in (('先手节点',first),('回合开始节点',start)): print(name,len(v),'不跑',sum(x[2]==SKIP for x in v),'要看选招',sum(x[2]&CHOICE>0 and x[2]<SKIP for x in v))

def deal(pool,seed,k,batch):
    rng=np.random.default_rng(seed+k)
    roster,levels=pool.rules.draw(rng,batch,6,k//batch%2)
    return pool.deal(rng,batch,roster,levels)[0]

def hunt(games,seed,batch=250):
    """找稀有节点：先不量、快跑一遍，只把冒出没量过节点的那几批重打一遍来实测。结果同样交给 learn。"""
    pool=Pool(); found=set(); hits=[]
    for k in range(0,games,batch):
        with lab32.play(pool,batch,seed+k,plan=deal(pool,seed,k,batch)) as e:
            new={x for x in e.unknown if '节点' in x}-found
        if new: found|=new; hits.append(k); print(seed+k,new,flush=True)
    out=dict(nodes={})
    for k in hits:
        with lab32.play(pool,batch,seed+k,audit=True,plan=deal(pool,seed,k,batch),each=lambda e:e.lib.lab_plan(e.ptr)) as e: out=json.loads(e.lib.lab_dump())
    json.dump(out['nodes'],open(f'nodes-{seed}.json','w'),ensure_ascii=False)
    print(f'{games} 局，没量过的节点 {sorted(found)}，重打 {len(hits)} 批')

def main(games=500,seed=760000,batch=125,show=12):
    pool=Pool(); records=[]
    for k in range(0,games,batch):
        plan=deal(pool,seed,k,batch)
        with lab32.play(pool,batch,seed+k,audit=True,plan=plan,each=lambda e:e.lib.lab_plan(e.ptr)) as e:
            assert (e.info[:,0]==1).all(),e.info[e.info[:,0]!=1]
            out=json.loads(e.lib.lab_dump())
        records+=out['records']
    keys='seed round side slot pet skill p1 g1 p2 g2 actual first replaced diff why'.split()
    R=[dict(zip(keys,r)) for r in records]
    nodes=out['nodes']; json.dump(nodes,open(f'nodes-{seed}.json','w'),ensure_ascii=False)
    dry={k:v for k,v in nodes.items() if k[0] in 'PR'}; nodes={k:v for k,v in nodes.items() if k[0].isdigit()}
    print(f"先手时点节点 {len(nodes)}，改先制 {sum(v['first']>0 for v in nodes.values())}，写别处 {sum(bool(v['writes']) for v in nodes.values())}")
    beyond={k:v for k,v in dry.items() if mask(v['writes'])&~v['touch']}
    print('动了登记以外的东西',beyond,'空跑后没还原',out['leaks'])
    path=[r for r in R if (r['p2'],r['g2'])!=(r['actual'],r['first'])]
    # 词条 574 没夜之月在比较先手时给在场精灵挂魇昧，挂不挂得上当场掷抗性，再牵动后面看异常的先制（1002、2341）。
    # 空跑不猜随机，这一类单列，不算空跑错。
    rolled=[r for r in path if any(d.startswith('掷随机') for d in r['diff'])]; path=[r for r in path if r not in rolled]
    same=[r for r in R if not r['diff'] or r['why']&4] # 4：没变却错，附了经过
    veiled=[r for r in same if r['why']&8]
    wrong=[r for r in same if r not in rolled and not r['why']&9 and (r['p1'],r['g1'])!=(r['actual'],r['first'])]
    late=[r for r in R if r['diff'] and not r['why']&4 and (r['p1'],r['g1'])!=(r['actual'],r['first'])]
    print(f'决策 {len(R)}；空跑与引擎不等 {len(path)}，另有当场掷随机才定的 {len(rolled)}；局面没变 {len(same)}（{len(same)/len(R):.2%}），其中预告错 {len(wrong)}，依赖对手未公开信息所以没算进预告的 {len(veiled)}；'
          f'局面变了 {len(R)-len(same)}（{1-len(same)/len(R):.2%}），其中预告与实际不同 {len(late)}')
    foe=[r for r in late+wrong if r['why']&1]; late=[r for r in late if not r['why']&1]
    count=lambda v,n=25: collections.Counter((r['pet'],r['skill']) for r in v).most_common(n)
    print('错在对手本回合选了什么招（选招时无从知道）',len(foe),count(foe))
    print('错在局面真变了',len(late),count(late,40))
    for r in late[::max(1,len(late)//show)]: print('  ',{k:x for k,x in r.items() if k!='diff'},r['diff'][:14])
    print('实际先制分布',collections.Counter(r['actual'] for r in R).most_common(12),'必先',collections.Counter(r['first'] for r in R))
    for name,v in (('空跑不等',path),('没变却错',wrong)):
        print(name,'按精灵和招式',collections.Counter((r['pet'],r['skill']) for r in v).most_common(20))
        for r in v[:show]: print('  ',{k:x for k,x in r.items() if k!='diff'},r['diff'][r['diff'].index('空跑：') if '空跑：' in r['diff'] else 0:][:20])
    print('变了的都是什么',collections.Counter(d.split('#')[0][3 if d[0].isdigit() else 0:] for r in R for d in r['diff']).most_common(25))
    return not path and not wrong and not beyond and not out['leaks'] and bool(same)

if __name__=='__main__':
    if sys.argv[1]=='learn': sys.exit(learn(*sys.argv[2:]))
    if sys.argv[1]=='hunt': sys.exit(hunt(*map(int,sys.argv[2:])))
    sys.exit(not main(*map(int,sys.argv[1:])))
