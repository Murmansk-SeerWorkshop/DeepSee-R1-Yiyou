from pathlib import Path
import json
OBS = json.loads(Path(__file__).with_name('observed315.json').read_text())
LEVEL, = OBS['levels']
MAX_DV = max((d for rows in OBS['profiles'].values() for d, _, _ in rows))

def priors(config):
    tiers = sorted(config['tiers'], key=lambda t: 0 if t == 'low' else int(t))
    out = dict.fromkeys(tiers, 0.0)
    for pair, mass in config['tierMix'].items():
        a, b = pair.split('/')
        other = tiers if b == '*' else tiers[tiers.index(b[:-1]):] if b.endswith('+') else [b]
        out[a] += mass / 2
        for tier in other:
            out[tier] += mass / (2 * len(other))
    return out

def variants(pet):
    for v in candidates(pet):
        if 'gems' in v:
            yield v
            continue
        binding = GEMS['byPet'].get(str(pet['id']))
        if not binding:
            yield v
            continue
        weight = GEMS['bindingProbability']
        if not 0 < weight < 1:
            raise ValueError('gem mixture must retain both arms')
        yield dict(v, weight=v['weight'] * (1 - weight))
        yield dict(v, weight=v['weight'] * weight, gems=binding)
GEMS = json.loads(Path(__file__).with_name('gems315.json').read_text())

def candidates(pet):
    pid = str(pet['id'])
    profiles = OBS['profiles'].get(pid)
    bars = OBS['bars'].get(pid)
    for v in pet['variants']:
        if not profiles:
            yield dict(v, cultivate=dict(v['cultivate'], level=LEVEL, dv=MAX_DV))
            continue
        count = sum((row[-1] for row in profiles))
        for dv, star, n in profiles:
            cv = dict(v['cultivate'], dv=dv, level=LEVEL)
            tid = 0 if star is None else OBS['stars'][str(v['traitId'])][str(star)]
            item = dict(v, cultivate=cv, traitId=tid, weight=v['weight'] * n / count)
            if not bars:
                yield item
                continue
            total = sum((m for _, m in bars))
            for moves, m in bars:
                yield dict(item, skills=moves or v['skills'], weight=item['weight'] * m / total)
