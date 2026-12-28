"""只在动作已经确定之后评分。绝不改变输入特征、合法集或损失。"""
import numpy as np
OPTIONS='eligible_one eligible_long eligible_swap eligible_skill eligible_either eligible_both long_no_swap long_no_swap_cure long_stuck long_stuck_cure'.split()

def counts(info,mask,action,cure):
    use=(info[:,5]==0)&(info[:,6]>0)&mask[:,cure]
    one=use&(info[:,18]==1)
    many=use&(info[:,18]>=2)
    can_swap=mask[:,5:11].copy()
    can_swap[np.arange(len(info)),info[:,8]]=False
    swap=use&can_swap.any(1)
    dispel=use&(mask[:,:5]&((info[:,19,None]&(1<<np.arange(5)))!=0)).any(1)
    no_swap=many&~swap
    stuck=no_swap&~dispel
    took=action==cure
    return np.column_stack((one,many,swap,dispel,swap|dispel,swap&dispel,no_swap,no_swap&took,stuck,stuck&took))

def describe(c):
    covered=c.get('eligible_one',0)+c.get('eligible_long',0)
    return dict(covered=covered,unclassified=c['cure_available']-covered,
        **{k:c.get(k,0) for k in OPTIONS},long_no_swap_rate=(
        c['long_no_swap_cure']/c['long_no_swap'] if c.get('long_no_swap') else None))
