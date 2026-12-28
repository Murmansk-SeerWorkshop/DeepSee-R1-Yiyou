"""比较对面十二只原始携带名单有无某成员时，同一己方选手的行为差异。"""
import numpy as np

def variation(ids,paired):
    # 每行含对局两席。整局置换对面名单，自己的可选集合及已选结果固定。
    n=len(ids)
    raw=np.concatenate(paired,axis=0)
    opp=raw[:,::-1,0,:].astype(np.float32)
    terms=raw[:,:,1:,:].reshape(-1,3*n).T.astype(np.float32)
    totals=terms.sum(1,keepdims=True)
    def scores(opponent):
        present=terms@opponent.reshape(-1,n)
        absent=totals-present
        metrics=[]
        for j in (0,1):
            base=slice(n*j,n*(j+1))
            yes=slice(n*(j+1),n*(j+2))
            valid=(present[base]>=50)&(absent[base]>=50)
            diff=present[yes]/np.maximum(present[base],1)-absent[yes]/np.maximum(absent[base],1)
            metrics.append((np.where(valid,np.abs(diff),-1.),diff,present[base],present[yes],absent[base],absent[yes]))
        return metrics
    actual=scores(opp)
    rng=np.random.default_rng(87811)
    null=np.asarray([[item[0].max(1) for item in scores(opp[rng.permutation(len(opp))])] for _ in range(199)])
    out={}
    for j,key in enumerate(('pick','lead')):
        gap,diff,n1,k1,n0,k0=actual[j]
        active=gap.max(1)>=0
        details=[]
        for i in np.flatnonzero(active):
            best=gap[i].argmax()
            noise=null[:,j,i]
            noise=noise[noise>=0]
            if not len(noise): continue
            details.append(dict(id=ids[i],opponent=ids[best],gap=float(gap[i,best]),
                signed=float(diff[i,best]),with_n=int(n1[i,best]),with_y=int(k1[i,best]),
                without_n=int(n0[i,best]),without_y=int(k0[i,best]),
                null_median=float(np.median(noise)),null_p95=float(np.quantile(noise,.95))))
        if not details:
            out[key]=None
            continue
        sims=null[:,j,active]
        sims=np.nanmedian(np.where(sims<0,np.nan,sims),axis=1)
        out[key]=dict(median=float(np.median(gap.max(1)[active])),null_median=float(np.nanmedian(sims)),
                      null_p95=float(np.nanquantile(sims,.95)),details=details)
    return out
