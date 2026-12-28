"""读取正式 pvpBan.json，在真实发牌、禁用和选人接口上验收。"""
import json
import numpy as np
from draft import Draft,FILE
from env import Pool

def verify(ids,rules):
    assert ids.shape[2] in (6,12)
    illegal=np.any(np.diff(np.sort(ids,axis=2),axis=2)==0,axis=2)
    for row in rules:
        illegal|=np.isin(ids,row["name"]).sum(axis=2)>row["quantity"]
    assert not illegal.any(),f"ROSTER_VIOLATION teams={illegal.sum()}"

def main():
    pool=Pool()
    rules=json.loads(FILE.read_text())["data"]
    print("官方数量",[(r["quantity"],len(r["name"]),int(np.isin(pool.ids,r["name"]).sum())) for r in rules])
    rng=np.random.default_rng(13335)
    done=0
    for _ in range(40):
        n=250
        bag,levels=pool.rules.draw(rng,n,12,0)
        verify(pool.ids[bag],rules)
        plan,_=pool.deal(rng,n)
        verify(pool.pet_ids[plan[:,:,:96:16]],rules)
        board=Draft(pool,bag,levels)
        chosen=[]
        alternative=Draft(pool,bag,levels)
        for t in range(9):
            x,m=board.view()
            assert np.all(m.sum(-1)==(12-t if t<3 else 9-(t-3)))
            score=np.where(m,rng.random(m.shape),-1)
            rank=score.argsort(2)
            action=rank[:,:,-1]
            other=action.copy()
            _,am=alternative.view()
            alt_scores=np.where(am[:,1],rng.random((n,18)),-1)
            alt_scores[np.arange(n),action[:,1]]=-1
            other[:,1]=alt_scores.argmax(1)
            if t==3:
                other[:,1]=action[:,1]
            chosen.append(action)
            board.commit(action)
            alternative.commit(other)
            if t in (0,1,4,5,6,7):
                obs,mask=board.view()
                alt,alt_mask=alternative.view()
                # 我方尚未获知对方正在输入的选择。
                assert np.array_equal(obs[:,0],alt[:,0]) and np.array_equal(mask[:,0],alt_mask[:,0])
            if t==2:
                assert not np.array_equal(board.view()[1][:,0],alternative.view()[1][:,0])
                alternative=Draft(pool,bag,levels)
                for a in chosen:
                    alternative.commit(a)
        idx=np.arange(n)[:,None]
        sides=np.arange(2)
        for s in range(2):
            assert np.all(board.banned[:,s].sum(1)==3)
            for ban in chosen[:3]:
                assert board.banned[np.arange(n),s,ban[:,1-s]].all()
        for k,a in enumerate(chosen[3:]):
            assert np.array_equal(board.order[:,:,k],bag[idx,sides,a])
            assert not board.banned[idx,sides,a].any()
        plan,_=pool.deal(rng,n,board.order,levels)
        assert np.array_equal(pool.pet_ids[plan[:,:,:96:16]],pool.ids[board.order])
        verify(pool.ids[board.order],rules)
        done+=n
    # 训练期另核抽样比例和共用打乱名单。
    plan,_=pool.deal(rng,10000,training=True)
    assert np.array_equal(plan[:,0,105:],plan[:,1,105:])
    standard=pool.rules.membership[pool.rules.labels]
    rate=(plan[:,0,105:]!=standard).any(1).mean()
    assert abs(rate-pool.cfg["shuffleRate"])<.025
    print("BP games",done,"teams",done*2,"illegal",0,"shuffle",rate,"hidden choices matched")

if __name__=="__main__":
    main()
