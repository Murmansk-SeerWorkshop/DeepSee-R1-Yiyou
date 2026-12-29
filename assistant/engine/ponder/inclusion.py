import math

def bench_inclusion(row, *, down=None, alive_only=False):
    bag = list(map(int, row['bag']))
    banned = set(map(int, row['bans']))
    hp = {int(p): float(h) for p, h in row['hp'].items()}
    if len(bag) != 12 or len(set(bag)) != len(bag) or min(bag) <= 0:
        raise ValueError('须提供对方十二个不同的公开精灵 ID')
    if not banned.issubset(bag) or any((not math.isfinite(h) or h < 0 for h in hp.values())):
        raise ValueError('公开禁选或血量与名单不符')
    current = int(row['pid'])
    active = current if down is None else int(down)
    known = set(hp) | {current, active}
    available = set(bag) - banned
    unseen = available - known
    remaining = len(bag) // 2 - len(known)
    if not known <= available or not 0 <= remaining <= len(unseen):
        raise ValueError('公开露面记录与可出战名额冲突')
    result = {}
    for pet in bag:
        if pet == active or pet in banned or (alive_only and hp.get(pet) == 0):
            result[pet] = 0.0
        elif pet in known:
            result[pet] = 1.0
        else:
            result[pet] = remaining / len(unseen)
    return result
