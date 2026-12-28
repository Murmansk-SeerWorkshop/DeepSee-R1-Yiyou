"""实跑收集编号，写 ids.json。引擎或名单更新后重跑一遍。
为什么实跑：编号有算出来的、工厂换招换出来的、替招临时编的，静态扫源码每来一种新写法就漏一种；
对局里真的出现过的才是全部要认的。源码扫描仍留着垫底，两边取并集。
同号的魂印和招式效果：一半批次正常发牌；另一批把同号招式换掉，让同一只身上两样都有的（如 2533）也分得开。"""
import copy
import json
import sqlite3
import sys
from pathlib import Path
import numpy as np
import lab32
from env import Pool
from paths import ENGINE
from schema21 import PUBLIC
from version import engine_id

HERE=Path(__file__).resolve().parent
con=sqlite3.connect((ENGINE/'scripts/data/processed/seer_unity.sqlite').as_uri()+'?mode=ro',uri=True)

def move_effects(move):
    row=con.execute('select side_effect from moves where id=?',(move,)).fetchone()
    return {v for v in json.loads(row[0] or '[]') if v>0} if row else set()

def pet_souls(pool):
    """名单里每只的魂印编号。"""
    out={}
    for pets,effect in con.execute('select pet_id,effect_id from effect_icon'):
        for p in json.loads(pets or '[]'):
            if p in pool.ids: out.setdefault(p,set()).add(effect)
    missing=set(pool.ids.tolist())-set(out)
    # 波克尔无魂印。仅接受原库中确有这个物种且没有隐藏招的情况。
    for i in missing.copy():
        if con.execute('''select 1 from monsters where id=? and name='波克尔'
                          and not exists(select 1 from hide_moves where pet_id=monsters.id)
                          and not exists(select 1 from sp_hide_moves where monster=monsters.id)''', (i,)).fetchone():
            out[i]=set()
            missing.remove(i)
    if missing: raise RuntimeError(f'查不到魂印的精灵 {missing}')
    return out

def cleaned(pool):
    """同号招式全部换成这只自己能学、不带同号效果的招；没得换的留着，收集时仍按两队实际配招认归属。"""
    souls=set().union(*pet_souls(pool).values())
    cfg=copy.deepcopy(pool.cfg)
    for p in cfg['pets']:
        rows=con.execute('select id from moves join monster_learnable_moves on move_id=id where monster_id=? order by power desc,id',(p['id'],))
        spare=[m for m, in rows if not move_effects(m)&souls]
        for v in p['variants']:
            for k,m in enumerate(v['skills']):
                if move_effects(m)&souls: v['skills'][k]=next((x for x in spare if x not in v['skills']),m)
    return Pool(cfg)

def main(games=3000,batch=250,seed=740000):
    pool=Pool()
    def collect(e): e.lib.lab_collect(e.ptr)
    unknown={}; failed=[]
    clean=cleaned(pool)
    for k in range(0,games,batch):
        rng=np.random.default_rng(seed+k)
        n=k//batch
        used=clean if n%3==2 else pool
        # 限额打乱一半：有几只在固定限额下一只都带不了，训练打乱时才上场。
        roster,levels=used.rules.draw(rng,batch,6,n%2)
        plan,_=used.deal(rng,batch,roster,levels)
        with lab32.play(used,batch,seed+k,each=collect,plan=plan) as e:
            bad=np.where(e.info[:,0]!=1)[0]
            if len(bad): failed.append(f'{"换招" if used is clean else "正常"} 种子 {(seed+k+bad).tolist()} {e.info[bad].tolist()}')
            unknown|={key:v[1] for key,v in e.unknown.items()}
    seen=json.loads(e.lib.lab_dump())
    listed=lambda p:{m for v in p.entries for m in v['skills']}
    seen['moves']=sorted(set(seen['moves'])-(listed(clean)-listed(pool)))  # 换进来的招不算名单里的
    old=json.loads((HERE/'ids.json').read_text())
    keep=old  # 只增不减：引擎小改后旧结果照样有用，行为变了的由 preview32 重新量出来并进来
    merged={k:keep[k]+sorted(set(seen[k])-set(keep[k])) for k in ('sources','moves','guarded')}
    origins={tuple(v[:3]):v[3] for v in keep['origins']}
    for v in seen['origins']: origins[tuple(v[:3])]=origins.get(tuple(v[:3]),0)|v[3]
    # 两队都没有这个魂印也没有这个招式：别的招式代发的。名单里没人有这个魂印才能这么定。
    souls=set().union(*pet_souls(pool).values())
    decided={v['id']:dict(soul=1,move=2)[v['by']] for v in PUBLIC['made_by'] if 'kind' not in v}
    left=[]
    for key in seen['unsettled']:
        sign=tuple(map(int,key.split()[:3]))
        if sign in origins: continue
        if key.endswith('两边都没有') and sign[0] not in souls: origins[sign]=2
        elif sign[0] in decided: origins[sign]=decided[sign[0]]
        else: left.append(key)
    out=dict(engine=engine_id(),**merged,origins=[[*k,v] for k,v in sorted(origins.items())],**{k:keep[k] for k in ('first','start','measured')})
    Path('ids.json').write_text(json.dumps(out)+'\n')  # 看过没问题再放回 see/
    Path('collect32.json').write_text(json.dumps(dict(seen,unknown=unknown),ensure_ascii=False))
    print({k:len(v) for k,v in out.items() if k!='engine'},'本次词表外',len(unknown),list(unknown.items())[:20])
    print('没上过场',sorted(set(pool.ids.tolist())-set(seen['pets'])),'异常',failed)
    print('两边都登记同一种票的号',[k for k,v in origins.items() if v==3],'没分清',left)

if __name__=='__main__': main(*map(int,sys.argv[1:]))
