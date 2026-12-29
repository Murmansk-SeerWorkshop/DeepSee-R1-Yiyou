from pathlib import Path
import json
import math
import numpy as np

def factors(r):
    hp = r['hp']
    known = set(hp)
    known.add(str(r['pid']))
    if r['death']:
        known.add(str(r['down']))
    roster = {str(p) for p in r['bag'] if p and p not in r['bans']}
    unseen = roster - known
    seats = len(r['bag']) // 2 - len(known)
    if seats < 0 or seats > len(unseen):
        raise ValueError(('公开阵容有冲突', r['game'], r['turn'], known, roster))
    dist = r['self']['replacement' if r['death'] else 'slots']
    opts = {}
    for pid, p in dist.items():
        if pid in known:
            inclusion = 1.0
        else:
            inclusion = seats / len(unseen)
        if inclusion > 0:
            h = hp[pid] if pid in hp else 1.0
            opts[pid] = (inclusion, h, r['rate'][pid], p)
    return (len(known), opts)

def ranking(opts, coeff, arm):
    if not opts:
        return {}
    if arm == 'mix':
        alpha, beta, gamma = coeff
    high = max((h for q, h, rate, p in opts.values()))
    values = {}
    for pid, (q, h, rate, p) in opts.items():
        if arm == 'full':
            val = q if h == high else 0.0
        elif arm == 'net':
            val = q * p
        elif arm == 'mix':
            val = q * h ** alpha * math.exp(beta * rate) * p ** gamma
        else:
            raise ValueError(arm)
        if val > 0:
            values[pid] = val
    return {k: v / sum(values.values()) for k, v in values.items()}
