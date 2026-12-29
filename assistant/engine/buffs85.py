import json
GROUPS = {(1, 1, 1): {5, 6, 58, 85, 218, 491, 813}, (1, 1, 2): {163, 570, 810}, (2, 1, 1): {347, 398, 582, 614, 800}, (1001, 1, 1): {13, 87, 135, 169, 170, 208, 238, 822, 827, 830}, (1001, 1, 2): {774, 784, 820, 829}, (1001, 2, 1): {3004, 3005}}
SCALED = {87, 135, 169, 238, 491, 774, 830}
SIDES = ('player', 'enemy')
CONTROL = {0, 6, 7, 8, 9, 15, 19, 22, 23, 27, 39, 40}
RESCUE = {300749: '修', 300750: '龙', 300751: '雷诺'}

def rescue(history, legal):
    left = dict.fromkeys(RESCUE, 5)
    for rec in history:
        for a in rec.get('actions', []):
            if isinstance(a, dict) and a.get('side') == 'player' and (a.get('item_id') in left):
                item = a['item_id']
                left[item] = max(0, left[item] - 1)
    return (left, [a for a in legal if left.get(a.get('item_id')) != 0])
NO_RED = set()
OWN_PARALYSIS = set()

def catalog(db):
    load_fallback(db)
    TRAITS.clear()
    for idx, eid, args, stars in db.execute('select idx,effect_id,args,star_level from new_se where stat=1'):
        TRAITS[idx] = (eid, tuple(map(int, (args or '').split())), stars)
    NO_RED.clear()
    OWN_PARALYSIS.clear()
    DRAIN_TAIL.clear()
    CAST_PARAMS.clear()
    PUBLIC_CASTS.clear()
    SILVER.clear()
    import re
    for code, suit in SUIT_ICONS.items():
        rows = list(db.execute('select id,cloths from suit where name=?', (suit,)))
        if len(rows) != 1:
            continue
        sid, parts = rows[0]
        items = set(json.loads(parts))
        desc = {text for item, text in db.execute('select item_id,desc from equip where suit_id=?', (sid,)) if item in items}
        if len(desc) != 1:
            continue
        match = re.fullmatch('背包内精灵造成的攻击伤害提升(\\d+)%；先出手时伤害再额外提升(\\d+)%', desc.pop() or '')
        if match and items:
            SILVER[code] = (sid, items, list(map(int, match.groups())))
    info = dict(db.execute('select id,info from effect_info'))
    counts = dict(db.execute('select id,args_num from effect_info'))
    result = {}
    for mid, category, raw, params in db.execute('select id,category,side_effect,side_effect_arg from moves'):
        try:
            ids = json.loads(raw or '[]')
        except ValueError:
            continue
        if not isinstance(ids, list) or any((type(i) is not int for i in ids)):
            continue
        for cmid, src, width in CAST_WINDOWS.values():
            if cmid != mid or ids.count(src) != 1 or counts.get(src) != width:
                continue
            try:
                raw_args = json.loads(params)
                if not isinstance(raw_args, list) or sum((counts[x] for x in ids)) != len(raw_args):
                    continue
                offset = sum((counts[x] for x in ids[:ids.index(src)]))
                tail = raw_args[offset:offset + width]
                if len(tail) == width and all((type(v) is int and v > 0 for v in tail)):
                    CAST_PARAMS[mid, src] = tail
            except (ValueError, TypeError, KeyError):
                pass
        for src in (1299, 1300, 1304, 1311, 2040, 1798, 1110, 723, 2528, 1834, 927, 1200, 2576, *{row[1] for row in PUBLIC_CAST.values()}):
            if ids.count(src) != 1:
                continue
            try:
                params0 = json.loads(params)
                offset = sum((counts[x] for x in ids[:ids.index(src)]))
                tail = params0[offset:offset + counts[src]]
                if len(tail) == counts[src] and all((type(v) is int and (v > 0 or (src == 448 and -6 <= v < 0) or (src == 1200 and j == 2 and (v == 0))) for j, v in enumerate(tail))):
                    CAST_PARAMS[mid, src] = tail
            except (ValueError, TypeError, KeyError):
                pass
        for src in CAST_SOURCES.intersection(ids):
            if ids.count(src) != 1:
                continue
            try:
                args = json.loads(params)
                if not isinstance(args, list) or len(args) != sum((counts[i] for i in ids)):
                    continue
                pos = sum((counts[i] for i in ids[:ids.index(src)]))
                data = args[pos:pos + counts[src]]
                if all((type(x) is int for x in data)):
                    PUBLIC_CASTS[mid, src] = data
            except (KeyError, TypeError, ValueError):
                pass
        if 2077 in ids:
            try:
                args = json.loads(params)
                pos = sum((counts[i] for i in ids[:ids.index(2077)]))
                row = args[pos:pos + counts[2077]]
                if len(row) == 4 and all((type(x) is int and x > 0 for x in row)):
                    DRAIN_TAIL[mid] = row
            except (ValueError, KeyError, TypeError):
                pass
        if 2430 in ids:
            OWN_PARALYSIS.add(mid)
            try:
                args = json.loads(params or '[]')
                pos = sum((counts[i] for i in ids[:ids.index(2430)]))
                if isinstance(args, list) and args[pos:pos + counts[2430]] == [40]:
                    NO_RED.add(mid)
            except (ValueError, KeyError, TypeError):
                pass
        text = ' '.join((info.get(i) or '' for i in ids))
        force = any(('强制执行' in (info.get(i) or '') for i in ids if i != 2380))
        result[mid] = (category, '无视攻击免疫' in text or '无视对手攻击免疫' in text, force, '技能无效时' in text)
    return result
PASSIVE = {2328: None, 2329: None, 2330: None, 2331: None, 3002: 3577, 3003: 3577, 3018: 3586, 3019: 3586, 3999: 4468, 4000: 4468, 4001: 4468, 4066: 4500, 4067: 4500, 4068: 4500, 2966: 3541, 3115: 3673, 3183: 3739, 3204: 3425, 3234: 3788, 3235: 3788, 3862: 4358, 3863: 4358, 4057: 4510, 4109: 4554, 4110: 4554, 4111: 4554, 4200: 3613, 4201: 3613, 4202: 3613, 4342: 4676, 4350: 4717, 4416: 3896, 4206: 4622, 4432: 4766, 4433: 4766, 4434: 4766, 4621: 4942}
ROUNDS = {907: (3311, 3), 425: (4971, 1), 71: (0, 7), 76: (4717, 7), 404: (3673, 3), 419: (3788, 2), 433: (4706, 1), 651: (0, 2), 802: (0, 3), 104: (0, 2), 127: (0, 2), 180: (0, 3), 201: (4865, 2), 269: (4865, 1), 333: (0, 3), 379: (4004, 3), 489: (4903, 2), 340: (3516, 3), 542: (4187, 3), 546: (4766, 3), 646: (0, 5), 756: (4706, 2), 848: (4903, 3), 68: (4865, 2), 154: (0, 3), 308: (4942, 3), 353: (3847, 2), 369: (3541, 5), 440: (0, 4), 539: (0, 4), 575: (3896, 1), 643: (4554, 4), 819: (0, 7), 861: (3711, 1), 899: (4950, 1)}
CHARGES = {230: 4995, 242: 4947, 573: 4004, 116: 0, 274: 0, 292: 4706, 352: 0, 370: 3541, 641: 4554, 801: 4706, 841: 4950, 870: 3847, 875: 3541}
SPIRIT = {4147: 4586, 4258: 4661, 4443: 3516, 4590: 4004, 4591: 4004, 4593: 4004, 4462: 3524, 4463: 3524, 4415: 3896, 694: 4554}
BOOK = (4554, 4549, 4550, 4551, 4552, 4553)
NEXT = {3020: 3586, 3122: 3739, 4508: 4865, 4513: 4865, 4510: 4865, 4515: 4361, 3933: 3847, 3121: 3847, 3203: 3425, 2809: 3425, 4298: 4676}
COUNTED = {915, 4654, 410, 538, 791, 803, 253, 357, 698, 757, 890} | set(CHARGES) | set(SPIRIT) | {788, 743, 2965, 4639, 560, 4564, 290, 913}
PUBLIC_RULES = {900: {(1, 1, 1): {4950: (2585, 'round')}}, 899: {(1, 1, 1): {3886: (781, 'round'), 4902: (781, 'round'), 4762: (478, 'round')}}, 2965: {(2, 2, 1): {3541: (1133, 'once')}}, 4639: {(2, 2, 1): {13311: (2567, 'once')}}, 123: {(1, 1, 1): {4762: (584, 'chance')}}, 4576: {(1001, 2, 1): {4915: (2520, 'priority')}}}
CAST_ICONS = {365: (1, 1, 1154, {3739: 26425, 4004: 29412}), 404: (1, 1, 1235, {4354: 27923}), 723: (1, 1, 1786, {4354: 27923}), 788: (2, 2, 1786, {4354: 27923}), 824: (1, 2, 2355, {3739: 29211}), 108: (1001, 1, 1044, {3941: 37239, 4125: 38247}), 295: (1001, 1, 985, {4766: 37911})}
SUIT_ICONS = {2286: '银翼骑士套装'}
SILVER = {}
DRONES = {202: (4258, 2545)}

def drone_count(p, team, history, side):
    rows = [v for v in p.get('signs', ()) if isinstance(v, dict) and v.get('id') in DRONES]
    if len(rows) != 1:
        return None
    sign = rows[0]
    owner, soul = DRONES[sign['id']]
    hosts = [v for v in team.get('pets', ()) if v.get('pet_id') == owner]
    if len(hosts) != 1:
        return None
    host = hosts[0]
    ids = [host['soul_id']] if 'soul_id' in host else [e.get('effect_id') for e in host.get('effects', ()) if e.get('status') == 5]
    if ids != [soul] or sign.get('sp') != 0 or sign.get('turns') != 0:
        return None
    n = sign.get('lv')
    if type(n) is not int or not 0 < n <= 5:
        return None
    if p['pet_id'] != owner:
        prior = [rec['state'][side] for rec in history if rec.get('state', {}).get(side, {}).get('pet_id') == owner]
        if not prior or prior[-1].get('hp') != 0:
            return None
    return n
AWAKE_PAIRS = {118: (4946, 119)}

def lit_order(signs):
    lights = [v for v in signs if v.get('id') == 118 and (not v.get('engine_mark'))]
    if not lights:
        return []
    sp = lights[0].get('sp')
    if len(lights) > 1 or lights[0].get('lv') != 0 or lights[0].get('turns') != 0 or (type(sp) is not int) or (not 0 < sp < 10000):
        return None
    lit = sorted(((int(n), slot) for slot, n in enumerate(f'{sp:04}') if n != '0'))
    if [n for n, _ in lit] != list(range(1, len(lit) + 1)):
        return None
    return [slot for _, slot in lit]

def lit_awake(p, sign):
    spec = AWAKE_PAIRS.get(sign.get('id'))
    if not spec or p.get('pet_id') != spec[0] or sign.get('lv') != 0 or (sign.get('turns') != 0):
        return None
    sp = sign.get('sp')
    if type(sp) is not int or sorted(str(sp)) != list('1234'):
        return None
    awake = [x for x in p['signs'] if isinstance(x, dict) and x.get('id') == spec[1]]
    if len(awake) == 1 and type(awake[0].get('lv')) is int and (0 < awake[0]['lv'] <= 3):
        return awake[0]['lv']
CAST_SOURCES = {row[2] for row in CAST_ICONS.values()}
PUBLIC_CASTS = {}

def cast_icon(i, key, n, d, z, side, pet, battle):
    if not battle or i not in CAST_ICONS or (not 0 < n < 10000):
        return None
    sp, origin, src, hosts = CAST_ICONS[i]
    if key != (sp, 1, origin) or type(z) is not int or (z and sp != 1001) or (not isinstance(d, list)) or (not d) or (d[0] != n):
        return None
    if any((type(x) is not int for x in d)):
        return None
    actor = side if origin == 1 else SIDES[1 - SIDES.index(side)]
    for age, t in enumerate(reversed(battle['turns']), 1):
        end = t.get('state', {})
        if end.get(side, {}).get('pet_id') != pet:
            return None
        for a in t.get('actions', ()):
            if a.get('side') != actor or a.get('not_executed'):
                continue
            mid = a.get('skill_id')
            tail = PUBLIC_CASTS.get((mid, src))
            if not tail:
                continue
            if hosts.get(end.get(actor, {}).get('pet_id')) != mid:
                return None
            if sp == 1001:
                if len(tail) == 1 and d == [n, z] and (z == tail[0] + 1) and (n <= tail[0]) and (age <= tail[0]):
                    return (n, src)
                return None
            if i == 788:
                if len(tail) == 2 and len(d) == 1 and (n == tail[1]):
                    return (n, src)
                return None
            if not n <= tail[0] or age > tail[0]:
                return None
            if i == 365:
                if len(tail) != 3 or tail[2] not in (0, 1) or d[1:] != tail[1:2]:
                    return None
            elif d[1:] != tail[1:]:
                return None
            return (n, [src, *tail[1:]])
    return None
DRAIN_TAIL = {}
CAST_PARAMS = {}
PUBLIC_CAST = {745: ((4163,), 2228, (1, 1, 2)), 50: ((4995,), 165, (1, 1, 1)), 443: ((3586,), 1336, (1, 1, 1)), 267: ((4921,), 920, (1001, 1, 1)), 225: ((4762,), 803, (1, 1, 1)), 193: ((4911,), 741, (1, 1, 1)), 203: ((4706,), 766, (1, 1, 2)), 915: ((3994,), 2635, (2, 1, 1)), 410: ((3788,), 1256, (2, 1, 1)), 538: ((4361,), 1645, (2, 1, 1)), 791: ((4697,), 2243, (2, 1, 1)), 634: ((4911,), 2039, (1, 1, 1)), 76: ((4717,), 448, (1, 1, 1)), 879: ((3711,), 2479, (1, 1, 2)), 271: ((13311,), 924, (1001, 1, 1)), 725: ((13311,), 1886, (1, 1, 1)), 803: ((4706, 4995), 2271, (2, 1, 1)), 888: ((4004,), 1154, (1, 1, 1)), 482: ((4950, 4361, 4586), 1449, (1, 1, 2)), 253: ((4915,), 1876, (2, 1, 1)), 649: ((4946, 4950), 2097, (1, 1, 2)), 698: ((4586, 13311), 2087, (2, 1, 1)), 822: ((3524,), 2334, (1001, 1, 1)), 65: ((3311,), 417, (1, 1, 1)), 401: ((4902,), 1226, (1, 1, 1)), 357: ((4125,), 1121, (2, 1, 1)), 757: ((4706,), 2238, (1, 1, 1)), 890: ((4930,), 2528, (2, 1, 1))}
PUBLIC_SOUL = {4626: ((4947,), 2547, (1001, 2, 1)), 2690: ((3311,), 922, (1, 2, 1)), 4654: ((3994,), 2579, (2, 2, 1)), 4530: ((4661,), 2492, (1, 2, 2)), 4592: ((4004,), 2532, (1001, 2, 1)), 4613: ((4950,), 2545, (1, 2, 2))}

def soul_receipt(battle, side, pet, i, key, n, d, z, current):
    hosts, src, origin = PUBLIC_SOUL[i]
    if not battle or key != origin or pet not in hosts or (type(z) is not int):
        return None
    if i == 4626:
        if not (isinstance(d, list) and len(d) == 3 and all((type(x) is int for x in d)) and (n == d[0] == 1) and (z == d[2] == 2) and (d[1] > 0)):
            return None
        if not battle['turns']:
            return None
        last = battle['turns'][-1].get('state', {}).get(side, {})
        if last.get('pet_id') != pet:
            return None
        proof = [r for r in last.get('buffs', ()) if r.get('id') == i]
        if proof != [dict(id=i, sp_type=key[0], source_type=key[1], source_id=key[2], num=n, extra=z, data=d)]:
            return None
    elif z or d != [n] or type(d[0]) is not int or (n != 1):
        return None
    caster = side if i in (4654, 4592, 2690, 4626) else SIDES[1 - SIDES.index(side)]
    pid = {4626: 4947, 2690: 3311, 4592: 4004, 4654: 3994, 4530: 3711, 4613: 4258}[i]
    players = [p for p in battle['players'][caster].get('pets', ()) if p.get('pet_id') == pid]
    if len(players) != 1:
        return None
    p = players[0]
    souls = [p['soul_id']] if 'soul_id' in p else [e.get('effect_id') for e in p.get('effects', ()) if e.get('status') == 5]
    if souls != [src]:
        return None
    if i == 4626:
        return (n, d[1])
    if i == 4530:
        if not any((v.get('id') == 156 and v.get('lv', 0) > 0 for v in current[caster].get('signs', ()))):
            return None
    elif current[caster].get('pet_id') != pid:
        return None
    return (n, src)

def public_cast(battle, side, pet, src):
    if not battle:
        return None
    for t in reversed(battle['turns']):
        current = t.get('state', {}).get(side, {}).get('pet_id')
        if current != pet:
            return None
        for a in reversed(t.get('actions', ())):
            if a.get('side') != side or a.get('not_executed'):
                continue
            if a.get('to_pet_id'):
                return None
            args = CAST_PARAMS.get((a.get('skill_id'), src))
            if args is not None:
                return args

def from_public_cast(battle, side, pet, i, key, n, d, z):
    hosts, src, origin = PUBLIC_CAST[i]
    if pet not in hosts or key != origin or type(z) is not int or (not battle):
        return None
    if i == 76:
        live = battle.get('_live', {})
        if live.get('trigger') != 'switch' or z or n <= 0 or (d != [n] + [0] * 6) or any((type(x) is not int for x in d)):
            return None
        a = public_cast(battle, side, pet, src)
        if not a or len(a) != 7 or n > a[0]:
            return None
        prev = battle['turns'][-1]['state'][side]
        rows = [b for b in prev.get('buffs', []) if b.get('id') == i]
        if len(rows) == 1 and rows[0] == dict(id=i, sp_type=key[0], source_type=key[1], source_id=key[2], num=n, extra=z, data=[n, *a[1:]]):
            return (n, a[1:])
        return None
    if i == 822:
        a = public_cast(battle, side, pet, src)
        if a and len(a) == 1 and ((n, z) in ((a[0], 0), (0, a[0]))) and (d == [a[0], 0]) and all((type(v) is int for v in d)):
            return (n, src)
        return None
    if i == 267:
        if not battle['turns'] or n != 1 or z != n or (not isinstance(d, list)):
            return None
        prev = battle['turns'][-1]
        if prev.get('state', {}).get(side, {}).get('pet_id') != pet:
            return None
        hits = [CAST_PARAMS[a['skill_id'], src] for a in prev.get('actions', ()) if a.get('side') == side and (not a.get('not_executed')) and ((a.get('skill_id'), src) in CAST_PARAMS)]
        if len(hits) == 1 and len(hits[0]) == 1 and (d == [n, *hits[0], z]) and all((type(v) is int for v in d)):
            return (n, [src, *hits[0]])
        return None
    if i == 271:
        a = public_cast(battle, side, pet, src)
        if a and len(a) == 2 and (0 < n <= a[0]) and (z in (0, a[0] + 1)) and (d == [n, a[1], a[0] + 1]) and all((type(v) is int for v in d)):
            return (n, [src, a[1]])
        return None
    if z or not 0 < n < 10000:
        return None
    if not isinstance(d, list) or not d or d[0] != n or (not all((type(x) is int and 0 <= x < 10000 for x in d))):
        return None
    if i == 745:
        foe = SIDES[1 - SIDES.index(side)]
        for age, t in enumerate(reversed(battle['turns'])):
            if t.get('state', {}).get(side, {}).get('pet_id') != pet:
                return None
            for a in t.get('actions', ()):
                if a.get('side') != foe or a.get('not_executed'):
                    continue
                args = CAST_PARAMS.get((a.get('skill_id'), src))
                if args is None:
                    continue
                if len(args) == 2 and age + n <= args[0] and (d == [n, args[1]]) and (0 < args[1] <= 100):
                    return (n, args[1])
                return None
        return None
    if i in (482, 649, 698, 879, 203):
        caster = side if i == 698 else SIDES[1 - SIDES.index(side)]
        for t in reversed(battle['turns']):
            frame = t.get('state', {})
            if i in (482, 649) and frame.get(side, {}).get('pet_id') != pet:
                break
            for action in reversed(t.get('actions', ())):
                if action.get('side') != caster or action.get('not_executed'):
                    continue
                args = CAST_PARAMS.get((action.get('skill_id'), src))
                if args is None:
                    continue
                if i == 482:
                    if frame.get(caster, {}).get('pet_id') == 4697 and len(args) == 2 and (n <= args[0]) and (d == [n, args[1]]):
                        return (n, args[1])
                    return None
                if i == 203:
                    if frame.get(caster, {}).get('pet_id') == 4911 and len(args) == 2 and (n <= args[0]) and (d == [n, args[1]]):
                        return (n, args[1])
                    return None
                if i == 879:
                    if frame.get(caster, {}).get('pet_id') == 3407 and len(args) == 2 and (n <= args[0]) and (d == [n, args[1]]):
                        return (n, args[1])
                    return None
                if frame.get(caster, {}).get('pet_id') != 4586 or d != [n]:
                    return None
                if i == 698 and args == [] and (n <= 2):
                    return (n, src)
                if i == 649 and len(args) == 1 and (n <= args[0]):
                    return (n, src)
                return None
        return None
    a = public_cast(battle, side, pet, src)
    if i == 915 and a == [] and (d == [1]) and (len(battle['turns']) >= 2):
        previous, last = battle['turns'][-2:]
        foe = SIDES[1 - SIDES.index(side)]
        before, after = (previous['state'][foe], last['state'][foe])

        def fine(p):
            if not isinstance(p.get('signs'), list):
                return None
            levels = [v.get('lv') for v in p['signs'] if v.get('id') == 235 and (not v.get('engine_mark'))]
            return 0 if not levels else levels[0] if len(levels) == 1 else None
        old, new = (fine(before), fine(after))
        if before['pet_id'] == after['pet_id'] and type(old) is int and (type(new) is int) and (new > old) and any((x.get('side') == side and (not x.get('not_executed')) and ((x.get('skill_id'), src) in CAST_PARAMS) for x in last['actions'])):
            return (n, src)
        return None
    if i == 791 and a == [] and (d == [1]):
        return (n, src)
    if not a:
        return None
    if i in (410, 538) and len(a) == (4 if i == 410 else 3) and (len(d) == 2) and (n <= a[-2]) and (d[1] == a[-1]):
        return (n, d[1])
    if i == 634 and len(a) == 4 and (n <= a[0]) and (d[1:] == a[1:]):
        if any((x.get('side') == side and (not x.get('not_executed')) and (CAST_PARAMS.get((x.get('skill_id'), src)) == a) for x in battle['turns'][-1]['actions'])):
            return (n, [src, *a[1:]])
    if i in (50, 443) and len(a) == 2 and (n <= a[0]) and (d == [n, a[1]]):
        return (n, [src, a[1]])
    if i == 225 and len(a) == 5 and (n <= a[3]) and (d == [n, a[4]]):
        return (n, a[4])
    if i == 193 and len(a) == 2 and (n <= a[0]) and (d == [n, a[1]]):
        return (n, d[1])
    if i == 803 and len(a) == 4 and (d == [n]) and (n <= a[3]):
        return (n, src)
    if i == 888 and len(a) == 3 and (n <= a[0]) and (d == [n, a[1]]) and (a[2] == 1):
        return (n, [src, *a[1:]])
    if i == 253 and d == [n] and (n <= a[-1]):
        return (n, src)
    if i == 757:
        if len(a) == 2 and d == [n] and (n <= a[1]):
            return (n, src)
    elif i == 890:
        if len(a) == 2 and len(d) == 2 and (n == 1):
            return (n, d[1])
    elif n <= a[0] and d[1:] == a[1:]:
        if i == 357 and len(d) == 2 and (d[1] <= 100):
            return (n, d[1])
        if i in (65, 401, 725) and len(d) == WINDOWS[i][2]:
            return (n, [src, *a[1:]])
    return None
CAST_WINDOWS = {(645, 4676): (28809, 2076, 4)}
WINDOWS = {634: ((4911,), 2039, 4), 271: ((13311,), 924, 3), 725: ((13311,), 1886, 3), 888: ((4004,), 1154, 2), 65: ((3311,), 417, 2), 401: ((4902,), 1226, 3), 385: ((4946,), 1200, 3), 898: ((4946,), 2576, 2), 431: ((3550,), 1299, 1), 432: ((3550,), 1300, 4), 436: ((4853,), 1311, 2), 636: ((4930,), 2040, 3), 433: ((3550, 4930), 1303, 1), 606: ((4853,), 1892, 4), 224: ((4677,), 802, 1), 586: ((4930,), 1818, 1), 620: ((4500,), 1984, 2), 12: ((4500,), 57, 2), 68: ((3432, 4677), 426, 2), 175: ((4921,), 707, 3), 243: ((3788,), 861, 2), 269: ((3586,), 922, 1), 273: ((4004, 4946), 927, 3), 279: ((3541,), 944, 2), 311: ((4930,), 1027, 2), 334: ((4915,), 1067, 4), 351: ((3613,), 1109, 2), 362: ((4358,), 1140, 2), 542: ((4677, 4875), 1674, 3), 547: ((3739,), 1695, 3), 621: ((4500,), 1993, 2), 631: ((4697,), 2021, 4), 645: ((4911,), 2076, 4), 697: ((4554,), 2077, 3)}

def cast_window(spec, battle, side, pid, key, n, d, z):
    mid, src, width = spec
    if key != (1, 1, 1) or type(z) is not int or z != 0 or (not battle):
        return None
    if not isinstance(d, list) or len(d) != width or (not all((type(v) is int and 0 < v < 10000 for v in d))):
        return None
    args = CAST_PARAMS.get((mid, src))
    if not args or d[0] != n or d[1:] != args[1:]:
        return None
    for age, t in enumerate(reversed(battle['turns'])):
        if age + n > args[0] or t.get('state', {}).get(side, {}).get('pet_id') != pid:
            break
        swaps = [r for r in t.get('replacements') or () if isinstance(r, dict) and r.get('side') == side]
        if swaps and (len(swaps) != 1 or swaps[0].get('to_pet_id') != pid):
            break
        for a in t.get('actions') or ():
            if not isinstance(a, dict) or a.get('side') != side:
                continue
            if a.get('to_pet_id') or a.get('action_type') == 'switch':
                return None
            if a.get('skill_id') == mid and (not a.get('not_executed')):
                return (n, [src, *d[1:]])
        if swaps:
            break
    return None

def window_receipt(i, key, pet, n, d, z):
    if i not in WINDOWS or key != (1, 1, 1) or z or (not n) or (d[0] != n):
        return None
    hosts, source, width = WINDOWS[i]
    if pet not in hosts or len(d) != width:
        return None
    if i == 385:
        if not 0 < d[1] <= 100 or not 0 <= d[2] <= 41:
            return None
    elif i == 362:
        if d[1] != 0:
            return None
    elif not all((x > 0 for x in d[1:])):
        return None
    if i in (68, 279, 620) and d[1] > 100:
        return None
    return (n, [source, *d[1:]])

def receipt(code, key, pet, n, d, extra):
    spec = PUBLIC_RULES.get(code, {}).get(key, {}).get(pet)
    if not spec or extra or n <= 0 or (d[0] != n):
        return None
    source, unit = spec
    if unit == 'round' and len(d) == 1:
        return (n, source)
    if unit == 'once' and d == [1]:
        return (n, source)
    if unit == 'chance' and len(d) == 2 and (0 < d[1] <= 100):
        return (n, d[1])
    if unit == 'priority' and d == [1, 1]:
        return (n, d[1])
    return None

def live_effect(i, key, n, d, b, pet, other):
    z = b.get('extra')
    if not (type(z) is int and 0 <= n < 10000 and isinstance(d, list) and d and all((type(x) is int and -10000 < x < 10000 for x in d))):
        return None
    if key == (1001, 1, 1) and n > 0 and (d == [n, z]) and (z > n):
        if (i, pet) in ((332, 4677), (829, 4921)):
            return (n, {332: 1060, 829: 2144}[i])
    if key == (1001, 1, 2) and i == 828 and (other == 4865) and (n > 0) and (z > n) and (d == [n, z]):
        return (n, 2471)
    if key == (1, 1, 2) and n > 0 and (d == [n]) and (not z):
        source = {(867, 13311): 2444, (908, 3311): 2616, (908, 3994): 2655, (649, 4586): 2097}.get((i, other))
        if source:
            return (n, source)
    if key == (1, 2, 2) and i == 4597 and (other == 4930) and (n > 0) and (d == [n]) and (not z):
        return (n, 2533)
    if key == (1, 1, 1) and i == 648 and (pet == 4853) and (n > 0) and (d == [n]) and (not z):
        return (n, 2096)
    if key == (1001, 1, 1) and i == 317 and (pet == 4163) and (n > 0) and (d[0] == n) and (len(d) == 2) and (d[1] > n) and (z in (0, d[1])):
        return (n, 1034)
    if key == (1, 2, 2) and i in (4649, 4650) and (other == 4971) and (n > 0) and (d == [n]) and (not z):
        return (n, 2577)
    if key == (2, 1, 1) and i == 560 and (pet == 4358) and (n > 0) and (d == [n]) and (not z):
        return (n, 1747)
    if key == (2, 2, 1) and i == 4564 and (pet == 3311) and (n > 0) and (d == [n]) and (not z):
        return (n, 922)
    if n == 0 and z == 1 and (key == (1001, 2, 1)):
        if i == 4575 and pet == 4915 and (len(d) == 2) and (d[0] == 1) and (d[1] > 0):
            return (n, d[1])
        if i in (4547, 4548) and pet == 4902 and (d == [1]):
            return (n, None)
    if key == (1, 1, 1) and n > 0 and (not z) and (d[0] == n):
        if i == 889 and pet in (3432, 4930) and (d == [n]):
            return (n, 2527)
        if i == 353 and pet == 4971 and (len(d) == 2) and (d[1] > 0):
            return (n, d[1])
    if key == (1, 1, 2) and n > 0 and (not z) and (d[0] == n):
        if i == 781 and other in (4187, 4915) and (d == [n]):
            return (n, 2145)
        if i == 789 and other == 3516 and (d == [n]):
            return (n, 1803)
    if key == (1, 2, 1) and i in (4344, 4345) and (pet == 4697) and (n == 1) and (d == [n]) and (not z):
        return (n, 2298)
    if key == (2, 1, 1) and n > 0 and (not z):
        source = {(290, 3491): 972}.get((i, pet))
        if source and d == [n]:
            return (n, source)
        if i == 913 and pet == 4971 and (n == 1) and (len(d) == 2) and (d[0] == n) and (0 < d[1] <= 100):
            return (n, d[1])
    if i == 4576 and key == (1001, 2, 1) and (pet == 4915) and (n == 0) and (z == 1) and (d == [z, 1]):
        return (n, d[1])
    if i == 434 and key == (1001, 1, 1) and (pet in (3550, 4853)) and (len(d) == 3) and (d[0] == n) and (n > 0) and (d[2] > n) and (z in (0, d[2])):
        return (n, [1304, d[1]])
    wnd = window_receipt(i, key, pet, n, d, z)
    if wnd:
        return wnd
    if key == (1001, 1, 1) and (i, pet) in ((390, 3994), (390, 4163), (868, 13311)) and (n > 0) and (len(d) == 3):
        if d[0] == n and d[1] > 0 and (d[2] > n) and (z in (0, d[2])):
            return (n, d[1])
    if key == (1001, 2, 1) and n == 1 and (d[0] == n) and (len(d) == 2) and (d[1] > 0):
        if (i, pet) == (4575, 4915) and z == 0:
            return (n, d[1])
        if (i, pet) == (4623, 4947) and z == d[1]:
            return (n, d[1])
    if key == (1, 2, 1) and (i, pet) == (4625, 4947) and (n > 0) and (d == [n]) and (not z):
        return (n, None)
    if key == (1001, 1, 1) and n > 0 and (z in (0, n + 1)):
        if i == 580 and pet == 4361 and (len(d) == 5) and (d[3:] == [n, n + 1]) and (n == 1) and (0 < d[0] <= 100) and (d[2] > 0):
            return (n, [1798, *d[:3]])
        if i == 183 and pet == 3941 and (len(d) == 3) and (d[0] == n) and (d[1] > 0) and (d[2] == n + 1):
            return (n, d[1])
    if i == 2797 and pet == 3414 and (key == (2, 2, 1)) and (n == 1) and (not z) and (d == [n]):
        return (n, 1011)
    if i == 812 and pet == 4766 and (key == (2, 1, 1)) and (n > 0) and (not z) and (d == [n]):
        return (n, 2293)
    if i == 3121 and pet == 4126 and (key == (1001, 2, 1)) and (n == 1) and (len(d) == 3) and (d[0] == n) and (d[1] > 0) and (d[2] == n + 1) and (z in (0, d[2])):
        return (n, d[1])
    if key == (2, 1, 1) and n > 0 and (not z) and (d[0] == n):
        if i == 592 and pet == 4946 and (len(d) == 3) and (d[1] >= 0) and (0 <= d[2] <= 100):
            return (n, [1834, *d[1:]])
        if i == 884 and pet == 4930 and (len(d) == 2) and (n == 1) and (d[1] > 0):
            return (n, d[1])
    match = receipt(i, key, pet, n, d, z)
    if match is not None:
        return match
    if n == 1 and z == 0 and (d == [n]):
        if i in (4585, 4586) and key == (1001, 2, 2) and (other == 4921):
            return (n, None)
        if i == 743 and key == (2, 1, 1):
            return (n, None)
    if key == (1001, 1, 1) and i == 108 and (pet == 3788) and (0 < n <= 2) and (d == [n, 3]) and (z in (0, 3)):
        return (n, None)
    if key == (1001, 2, 1) and i in (4547, 4548) and (pet == 4902) and (n == 1) and (d == [1]) and (z == 0):
        return (n, None)
    if key == (1, 2, 1) and i == 4210 and (pet == 3941) and (0 < n <= 2) and (d == [n]) and (z == 0):
        return (n, None)
    if key == (3, 2, 1) and n == z == 0:
        if i in PASSIVE and PASSIVE[i] in (None, pet) and (d == [1]):
            return (0, None)
        if i == 4464 and pet == 3524 and (len(d) == 1) and (0 <= d[0] <= 50) and (not d[0] % 10):
            return (0, d[0])
    if key == (1001, 2, 1) and (NEXT.get(i) == pet or i == 4515):
        if i in (3020, 3122) and n == 1 and (z in (0, 2)) and (d == [1, 2]):
            return (n, None)
        if i in (4508, 4513):
            if 0 <= n <= 2 and z in (0, 1) and (d == [n + z, 1]):
                return (n, d[1])
        elif i in (4510, 4515, 4298):
            if n <= 1 and z in (0, 1) and (d == [n + z]):
                return (n, None)
        elif n == 1 and z in (0, 2) and (d == {3121: [1, 1, 2], 3933: [1, 2], 3203: [1, 2], 2809: [1, 2, 2]}.get(i)):
            return (n, d[1] if i in (3121, 2809) else None)
    if i == 242 and key == (1002, 1, 1) and (pet == 4947) and (n == 1) and (z == 0) and (len(d) == 1) and (d[0] > 0):
        return (n, d[0])
    if not n or d[0] != n:
        return None
    if i == 650 and key == (1001, 1, 1) and (pet == 4586) and (z in (0, 3)) and (len(d) == 3) and (d[2] == 3) and (d[1] > 0):
        return (n, d[1])
    if i in (4058, 4604, 4605) and key == (1, 2, 1) and (not z) and (len(d) == 1) and (n <= 2):
        return (n, None)
    if i == 860 and key == (1, 1, 2) and (not z) and (len(d) == 1):
        return (n, None)
    if i == 847 and key == (1, 1, 2) and (not z) and (len(d) == 3) and (0 < d[1] <= 100) and (0 <= d[2] <= 41):
        return (n, d[1:])
    if i in (9, 74) and key == (1, 1, 2) and (z == 0) and (len(d) == 2) and (1 < d[1] <= 100):
        return (n, d[1])
    if i == 434 and pet == 4361 and (key == (1001, 1, 1)) and (z in (0, 3)) and (len(d) == 3) and (d[2] == 3) and (0 < d[1] <= 100):
        return (n, d[1])
    if i == 750 and key == (1001, 1, 1) and (z == 3) and (d == [n, z]):
        return (n, None)
    if i == 782 and key == (1001, 1, 2) and (z in (0, 3)) and (d == [n, 3]) and (other == 3516):
        return (n, None)
    if i == 332 and key == (1001, 1, 1) and (z in (0, 2)) and (d == [n, 2]) and (pet == 4865):
        return (n, None)
    if i in (342, 390, 874) and key == (1001, 1, 1) and (z in (0, n + 1)) and (len(d) == 3) and (d[2] == n + 1) and (d[1] > 0):
        if i in (342, 390) and pet == 4950 or (i == 874 and pet == 3541):
            return (n, d[1])
    if z:
        return None
    if i == 781 and key == (1, 1, 2) and (len(d) == 1) and (other == 4125):
        return (n, None)
    if i == 352 and key == (2, 1, 2) and (len(d) == 1) and (other == 4354):
        return (n, 1110)
    if i in (749, 712) and key == (1, 1, 2) and (len(d) == 2) and (0 < d[1] <= 50):
        return (n, d[1])
    if i == 641 and pet == 4622 and (key == (2, 1, 1)) and (len(d) == 2) and (n <= 2) and (d[1] == 200):
        return (n, d[1])
    if i in CHARGES and key == (2, 1, 1) and (CHARGES[i] in (0, pet)):
        if i == 801:
            return (n, d[1:]) if len(d) == 3 and 0 < d[1] <= 100 and (0 <= d[2] <= 41) else None
        if i in (370, 641, 573):
            if len(d) == 2 and d[1] > 0:
                return (n, d[1])
        elif len(d) == 1:
            return (n, None)
    if i in SPIRIT and key == (2, 2, 1) and (SPIRIT[i] == pet):
        if i in (4443, 4590, 4591, 4593) and n != 1:
            return None
        if i == 694:
            if d == [1, 1]:
                return (n, d[1])
        elif len(d) == 1:
            return (n, None)
    if key == (1, 2, 1) and d == [n]:
        if i == 4630 and pet == 4950 and (n <= 2):
            return (n, None)
        if i in BOOK and pet == 4903 and (n <= 2):
            return (n, None)
        if i in (2536, 3384) and pet == 4950:
            return (n, None)
    if key == (1, 2, 2) and d == [n]:
        if i == 2534:
            return (n, None)
        if i in (4297, 4340, 4341) and other == 4676:
            return (n, None)
    if key == (1, 1, 1) and i in ROUNDS:
        pid, size = ROUNDS[i]
        if pid not in (0, pet) or len(d) != size:
            return None
        if i == 907 and (not 0 < n <= 4 or z or d != [n, 100, 31]):
            return None
        if i == 819:
            tail = FALLBACK.get((pet, tuple(d[1:])))
            return (n, d[1:] + [tail]) if tail else None
        if i in (71, 76) and (not any(d[1:]) or any((abs(k) > 6 for k in d[1:]))):
            return None
        if i == 404 and (not (0 < d[1] <= 100 and 0 < d[2] <= 5)):
            return None
        if i == 802 and (pet not in (4706, 4995) or not 0 < d[1] <= 100 or (not 0 <= d[2] <= 41)):
            return None
        if i in (419, 651) and d[1] <= 1:
            return None
        if i == 379 and (not (0 <= d[1] <= 41 and d[2] > 1)):
            return None
        if i in (68, 308, 643, 489) and (not 0 < d[1] <= 100):
            return None
        if i == 68 and d[1] != 100:
            return None
        if i in (369, 440, 154) and (not (0 < d[1] <= 100 and 0 <= d[2] <= 41)):
            return None
        if i in (104, 127, 180, 201, 333, 340, 539, 542, 546, 646, 756, 848) and (not all((v > 0 for v in d[1:]))):
            return None
        if i == 646 and d[-1] != 100:
            return None
        if i == 340 and d[1] > 41:
            return None
        if i == 201 and d[1] > 100:
            return None
        if i in (308, 643, 369, 440) and min(d[3:] or d[2:]) <= 0:
            return None
        if i == 353 and (not 0 < d[1] <= 1000):
            return None
        return (n, d[1:] if size > 2 else d[1] if size > 1 else None)
    return None
FALLBACK = {}

def load_fallback(db):
    sizes = dict(db.execute('select id,args_num from effect_info'))
    rows = db.execute('select id,side_effect,side_effect_arg from moves where id in (38392,29102)')
    table = {}
    for mid, effects, args in rows:
        ids = json.loads(effects)
        data = json.loads(args)
        if not isinstance(ids, list) or not isinstance(data, list) or ids.count(2320) != 1:
            continue
        if any((type(sizes.get(i)) is not int for i in ids)):
            continue
        if sum((sizes[i] for i in ids)) != len(data) or sizes[2320] != 8:
            continue
        off = sum((sizes[i] for i in ids[:ids.index(2320)]))
        d = data[off:off + 8]
        if not all((type(v) is int for v in d)) or not 0 < d[-1] <= 50:
            continue
        key = ({38392: 4903, 29102: 3516}[mid], tuple(d[1:7]))
        table[key] = d[-1]
    FALLBACK.clear()
    FALLBACK.update(table)
TRAITS = {}
PASSIVE_TRAITS = {2166: ((33,), 2), 2003: ((3,), 1), 2006: ((7,), 1), 2017: ((60,), 2), 2030: ((30, 146), 1), 2037: ((66,), 2), 2047: ((61, 149), 1), 2151: ((32, 151), 1), 2274: ((28,), 2)}
PERMANENT = {2889: (3491, 1086), 2663: (3291, 903), 2664: (3291, 903), 2665: (3291, 903), 2955: (3550, 1128), 2956: (3550, 1128), 2957: (3550, 1128), 2958: (3550, 1128), 3481: (3986, 1581), 3384: (3986, 1581), 4103: (4541, 2142), 4207: (4622, 2217), 4343: (4697, 2298), 4369: (3886, 2341), 4371: (4732, 2346)}

def active_proof(rt, battle, side, pid, code, data):
    if rt is None or battle is None:
        return None
    if code not in PASSIVE_TRAITS and code not in PERMANENT and (code not in (4398, 2297)):
        return None
    players = battle['players']
    if code == 2297:
        slot = rt.equipment(players)[0][SIDES.index(side)]
        if slot >= 0 and rt.pool.cfg['suits'][slot]['id'] == 387 and (data == [15]):
            return (0, data)
        return None
    if code == 4398:
        slot = rt.equipment(players)[0][SIDES.index(side)]
        if slot >= 0 and rt.pool.cfg['suits'][slot]['id'] == 462 and (data == [40]):
            return (0, data)
        return None
    candidates = [p for p in players[side].get('pets', ()) if p.get('pet_id') == pid]
    if len(candidates) != 1:
        return None
    pet = candidates[0]
    if code in PERMANENT:
        if 'soul_id' in pet:
            sid = pet['soul_id']
        else:
            souls = [e['effect_id'] for e in pet.get('effects', ()) if e.get('status') == 5]
            if len(souls) != 1:
                return None
            sid = souls[0]
        if (pid, sid) != PERMANENT[code]:
            return None
        if code == 3384 and data == [0]:
            return (0, data)
        if data == [{2889: 1, 2663: 1, 2664: 1, 2665: 8, 2955: 1, 2956: 10, 2957: 10, 2958: 1, 3481: 1, 3384: 1, 4103: 1, 4207: 1, 4343: 1, 4369: 60, 4371: 1}[code]]:
            return (0, data)
        return None
    idx = rt.read_trait(pet)
    if idx not in TRAITS:
        return None
    eid, args, stars = TRAITS[idx]
    family, width = PASSIVE_TRAITS[code]
    if eid not in family or len(data) != width:
        return None
    observed = (rt.arena.lib.live_hardness_pct(stars),) if code == 2003 else args[:width]
    if tuple(data) == observed:
        return (0, data)
    return None

def lei_paralysis_seen(battle, rt):

    def paralysis(rows):
        if not isinstance(rows, list) or not all((isinstance(x, dict) and type(x.get('id')) is int and (type(x.get('turns')) is int) for x in rows)):
            return None
        return any((x['id'] == 0 and x['turns'] > 0 for x in rows))
    if [p.get('soul_id') for p in battle['players']['enemy'].get('pets', ()) if p.get('pet_id') == 4946] != [2548]:
        return False
    history = battle['turns']
    for j, turn in enumerate(history):
        end = turn.get('state', {})
        if end.get('enemy', {}).get('pet_id') != 4946:
            continue
        side = turn.get('first')
        if side not in SIDES:
            continue
        attacks = [a for a in turn.get('actions', ()) if isinstance(a, dict) and a.get('side') == 'enemy' and (a.get('action_type') == 'skill') and (not a.get('not_executed'))]
        if len(attacks) != 1:
            continue
        move = attacks[0].get('skill_id')
        meta = rt.buff_moves.get(move)
        if not meta or meta[0] not in (1, 2) or move in OWN_PARALYSIS:
            continue
        if 'status_stages' in turn:
            stages = turn['status_stages']
            if not isinstance(stages, list) or not turn.get('server_round'):
                continue
            after = 102 if side == 'enemy' else 202
            for row in stages:
                if row.get('stage') != after or row.get('server_turn') != turn['server_round']:
                    continue
                cell = row.get('player', {})
                added = cell.get('added')
                if isinstance(added, list) and any((type(k) is int and k == 0 for k in added)) and (paralysis(cell.get('before')) is False) and (paralysis(cell.get('statuses')) is True):
                    return True
            continue
        if not j or side != 'enemy' or turn.get('replacements'):
            continue
        prev = history[j - 1]
        if type(turn.get('turn')) is not int or prev.get('turn') != turn['turn'] - 1:
            continue
        before = prev.get('state', {})
        if not all((type(before.get(s, {}).get('pet_id')) is int and before[s]['pet_id'] == end.get(s, {}).get('pet_id') and (type(before[s].get('hp')) is int) and (before[s]['hp'] > 0) for s in SIDES)):
            continue
        clicked = turn.get('clicked') or {}
        if clicked.get('action_type') == 'item' and clicked.get('item_id') == 300749:
            used = any((a.get('side') == 'player' and a.get('action_type') == 'item' and (a.get('item_id') == clicked['item_id']) and (not a.get('not_executed')) for a in turn['actions']))
            if used and paralysis(before['player'].get('statuses')) is True and (paralysis(end['player'].get('statuses')) is True):
                return True
            continue
        if clicked.get('action_type') != 'skill':
            continue
        if not any((a.get('side') == 'player' and a.get('not_executed') is True for a in turn['actions'])):
            continue
        if paralysis(before['player'].get('statuses')) is False and paralysis(end['player'].get('statuses')) is True:
            return True
    return False

def loki_layers(battle, side, rt):
    foe = next((s for s in SIDES if s != side))
    layers = 0
    hp = None
    was = False
    guard = entry = None
    unit = 0
    arcs = {}
    for j, turn in enumerate(battle['turns']):
        t = turn.get('turn')
        state = turn.get('state') or {}
        own, other = (state.get(side) or {}, state.get(foe) or {})
        if t != j + 1 or not own.get('pet_id') or (not other.get('pet_id')):
            return None
        on = own['pet_id'] == 4361
        for p in [*(own.get('bench_hp') or ()), own]:
            if p.get('pet_id') == 4361 and type(p.get('hp')) is int:
                hp = p['hp']
        attack = any((isinstance(a, dict) and a.get('side') == foe and (a.get('action_type') == 'skill') and (not a.get('not_executed')) and ((rt.buff_moves.get(a.get('skill_id')) or (0,))[0] in (1, 2)) for a in turn.get('actions') or ()))
        arc = sum((m.get('sp', 0) for m in other.get('signs') or () if isinstance(m, dict) and m.get('id') == 149))
        old = arcs.get(other['pet_id'], 0)
        if not unit and arc and (not old):
            unit = arc
        if attack and (not on) and (hp != 0):
            hurt = next((r.get('hurt') for r in turn.get('results') or () if isinstance(r, dict) and r.get('side') == foe), None)
            if guard == t and hurt == 0 and (arc == unit):
                layers = 0
            elif layers == 3 and arc > old:
                layers = 0
            layers = min(layers + 1, 3)
        if on:
            if not was:
                entry = t if layers == 3 else None
            if entry and t <= entry + 1 and (not (own.get('shield') and own.get('const_shield'))):
                guard = t + 1
        was = on
        arcs[other['pet_id']] = arc
    return layers

def read(current, state, notes, rt=None, battle=None):
    for side, name in zip(SIDES, ('我方', '对方')):
        if battle:
            if rt is not None:
                layers = loki_layers(battle, side, rt)
                if layers is not None:
                    state[side]['public_loki_layers'] = layers
            if side == 'enemy' and state[side]['pet_id'] == 4946 and (rt is not None) and lei_paralysis_seen(battle, rt):
                state[side]['public_lei_paralysis'] = True
            count = drone_count(state[side], battle['players'][side], battle['turns'], side)
            if count is not None:
                state[side]['public_drones'] = count
        raw = current[side].get('buffs')
        if side == 'player' and isinstance(raw, list):
            state[side]['mistike_ban'] = any((isinstance(b, dict) and (b.get('id'), b.get('sp_type'), b.get('source_type'), b.get('source_id')) == (4297, 1, 2, 2) and (type(b.get('num')) is int) and (b['num'] > 0) for b in raw))
        if raw is None:
            continue
        if not isinstance(raw, list):
            notes.append(name + '效果清单不全')
            continue
        observed = {}
        expired = set()
        uncertain = set()
        for b in raw:
            if not isinstance(b, dict) or any((type(b.get(k)) is not int for k in ('id', 'num', 'sp_type', 'source_type', 'source_id'))):
                notes.append(name + '效果清单不全')
                break
            i, n, d = (b['id'], b['num'], b.get('data'))
            key = (b['sp_type'], b['source_type'], b['source_id'])
            other = state[SIDES[1 - SIDES.index(side)]]['pet_id']
            pair = live_effect(i, key, n, d, b, state[side]['pet_id'], other)
            spec = CAST_WINDOWS.get((i, state[side]['pet_id']))
            if spec and pair is None:
                pair = cast_window(spec, battle, side, state[side]['pet_id'], key, n, d, b.get('extra'))
            if i in PUBLIC_SOUL:
                pair = soul_receipt(battle, side, state[side]['pet_id'], i, key, n, d, b.get('extra'), current)
            if i in PUBLIC_CAST and (not (i in (649, 76) and pair is not None)):
                pair = from_public_cast(battle, side, state[side]['pet_id'], i, key, n, d, b.get('extra'))
            if i in SILVER and key == (3, 2, 1) and (n == 0) and (b.get('extra') == 0) and battle:
                sid, parts, bonus = SILVER[i]
                worn = battle['players'][side].get('cloth_ids')
                if d == bonus and all((type(v) is int for v in d)) and isinstance(worn, list) and all((type(v) is int for v in worn)) and (parts <= set(worn)):
                    pair = (0, [sid, *d])
            if pair is None and i in CAST_ICONS:
                pair = cast_icon(i, key, n, d, b.get('extra'), side, state[side]['pet_id'], battle)
            if pair is None and key == (3, 2, 1) and (n == 0) and (type(b.get('extra')) is int) and (b['extra'] == 0) and isinstance(d, list) and d and all((type(x) is int for x in d)):
                pair = active_proof(rt, battle, side, state[side]['pet_id'], i, d)
            if i in (431, 432, 434, 436, 636) and pair and isinstance(pair[1], list):
                src, *payload = pair[1]
                casts = [CAST_PARAMS[a['skill_id'], src] for t in battle['turns'] for a in t.get('actions', ()) if isinstance(a, dict) and a.get('side') == side and (not a.get('not_executed')) and ((a.get('skill_id'), src) in CAST_PARAMS)] if battle else []
                if not casts or (src != 1299 and (not casts[-1] or casts[-1][0] < n or casts[-1][1:] != payload)):
                    pair = None
            if i in (580, 183, 884, 592, 385, 898) or (i == 273 and state[side]['pet_id'] == 4946):
                if pair:
                    src = {385: 1200, 898: 2576, 580: 1798, 183: 723, 884: 2528, 273: 927, 592: 1834}[i]
                    casts = [CAST_PARAMS[a['skill_id'], src] for t in battle['turns'] for a in t.get('actions', ()) if isinstance(a, dict) and a.get('side') == side and (not a.get('not_executed')) and ((a.get('skill_id'), src) in CAST_PARAMS)] if battle else []
                    if not casts:
                        pair = None
                    elif i == 580 and casts[-1] != d[:3]:
                        pair = None
                    elif i == 183 and casts[-1] != d[:2]:
                        pair = None
                    elif i == 884:
                        fraction, pct = casts[-1]
                        if fraction * d[1] != 100:
                            pair = None
                        else:
                            pair = (n, [src, fraction, pct])
                    elif i in (273, 592, 385, 898) and (casts[-1][0] < n or casts[-1][1:] != d[1:]):
                        pair = None
            if i == 352 and key == (2, 1, 2) and (n > 0) and (b.get('extra') == 0) and (d == [n]) and (not pair) and battle:
                for t in reversed(battle['turns']):
                    actions = t.get('actions', ())
                    if any((a.get('side') == side and a.get('to_pet_id') for a in actions)):
                        break
                    if any((a.get('side') != side and a.get('side') in SIDES and (not a.get('not_executed')) and (CAST_PARAMS.get((a.get('skill_id'), 1110)) == d) for a in actions)):
                        pair = (n, 1110)
                        break
            if i == 697 and pair and isinstance(pair[1], list):
                tails = {DRAIN_TAIL[a['skill_id']][3] for t in battle['turns'] for a in t.get('actions', ()) if isinstance(a, dict) and a.get('side') == side and (not a.get('not_executed')) and (a.get('skill_id') in DRAIN_TAIL) and (DRAIN_TAIL[a['skill_id']][1:3] == d[1:]) and (DRAIN_TAIL[a['skill_id']][0] >= n)} if battle else set()
                if len(tails) == 1:
                    pair[1].append(tails.pop())
                else:
                    pair = None
            if i in (2536, 3384) and key == (1, 2, 1) and (state[side]['pet_id'] in (3711, 4661, 4911)) and (0 < n <= 3 and b.get('extra') == 0 and (d == [n]) and any((x.get('id') == 62 and x.get('lv') == n for x in current[side].get('signs') or [] if isinstance(x, dict)))):
                pair = (n, None)
            if i in (2536, 3384) and key != (3, 2, 1) and (not any((isinstance(v, dict) and v.get('id') == 62 and (type(v.get('lv')) is int) and (0 < n <= v['lv']) for v in current[side].get('signs') or []))):
                pair = None
            if i == 900 and any((isinstance(x, dict) and x.get('id') == 901 for x in raw)):
                pair = None
            if pair is not None and i not in observed:
                if n == 0 and key[0] == 1001 and (b.get('extra') == 1):
                    expired.add(i)
                if n or i in PASSIVE or i == 4464 or (key == (3, 2, 1)):
                    observed[i] = pair
                continue
            if i not in GROUPS.get(key, ()) or not 0 <= n < 10000 or (not isinstance(d, list)) or (not d) or any((type(v) is not int for v in d)) or (i in SCALED and (len(d) < 2 or not 0 < d[1] <= 1000)) or (i in (3004, 3005) and state[side]['pet_id'] != 3577):
                uncertain.add(i)
                notes.append(f'{name}效果 #{i} 来源{key} 剩{n} 未校正')
                continue
            if n:
                observed[i] = (n, d[1] if i in SCALED else None)
        else:
            chenxi = {2328, 2329, 2330, 2331}
            if chenxi & observed.keys() and (not chenxi <= observed.keys() - uncertain):
                for i in sorted(chenxi & observed.keys() - uncertain):
                    uncertain.add(i)
                    notes.append(f'{name}效果 #{i} 来源(3, 2, 1) 剩0 未校正')
            p = state[side]
            p['buffs'] = {str(i): v for i, v in observed.items() if i not in uncertain}
            p['expired_buffs'] = sorted(expired - uncertain - observed.keys())
            if battle and len(battle['turns']) >= 2:
                prev = battle['turns'][-2].get('state', {}).get(side, {})
                drops = []
                for old in prev.get('buffs') or ():
                    if not isinstance(old, dict) or old.get('id') not in (698, 757):
                        continue
                    code = old['id']
                    if code == 757 and prev.get('pet_id') != p['pet_id']:
                        continue
                    if code in observed or code in uncertain:
                        continue
                    if type(old.get('num')) is not int:
                        continue
                    k = tuple((old.get(f) for f in ('sp_type', 'source_type', 'source_id')))
                    if from_public_cast(battle, side, prev.get('pet_id'), code, k, old['num'], old.get('data'), old.get('extra')):
                        drops.append(code)
                if drops:
                    p['spent_immunity'] = drops
            p['unmapped'] = sorted(uncertain)
            for i, (n, _) in p['buffs'].items():
                if int(i) in (2328, 2329, 2330, 2331):
                    notes.append(f'{name}效果 #{i} 晨曦套装')
                elif int(i) in PASSIVE or int(i) in PERMANENT or int(i) in PASSIVE_TRAITS or (int(i) in (4398, 2297)) or (int(i) in SILVER):
                    notes.append(f'{name}效果 #{i} 常驻已算')
                elif int(i) == 4464:
                    notes.append(f'{name}效果 #{i} 本次在场增伤{observed[4464][1]}%')
                else:
                    notes.append(f'{name}效果 #{i} 剩{n}' + ('次' if int(i) in GROUPS[2, 1, 1] or int(i) in COUNTED else '回合'))

def restrictions(state):
    own, foe = (state[s] for s in SIDES)
    if not own['hp']:
        return ([], set())
    a = {int(k) for k in own.get('buffs', {})}
    b = {int(k) for k in foe.get('buffs', {})} if foe['hp'] else set()
    hints = []
    if 163 in a:
        hints.append(f"我方被封回血，剩 {own['buffs']['163'][0]} 回合")
    block = set()

    def add(reason, kind):
        hints.append(reason)
        block.add(kind)
    if CONTROL & {s['id'] for s in own.get('statuses', []) if s['turns'] > 0}:
        add('被控住，放不出技能', 'stuck')
    if 4585 in a:
        add('属性技能被封', 'attr')
    if 4586 in a:
        add('攻击技能被封', 'attack')
    if 820 in a:
        add('攻击技能被封', 'attack')
    if 85 in b or 425 in b:
        add('属性技能被封', 'attr')
    if 784 in a:
        add('属性技能命中效果失效', 'attr_hit')
    mine, theirs = (set(own.get('unmapped', [])), set(foe.get('unmapped', [])) if foe['hp'] else set())
    if 750 in a:
        add('我方攻击技能本回合没用', 'dead')
    if 253 in b:
        block.update(('attack', 'attr'))
    if 698 in b:
        block.add('immune')
    if 2965 in b:
        block.add('hard_armor')
    if 295 in b or a & {649, 867, 908, 4650}:
        block.add('attr')
    if 4649 in a or 4613 in a:
        block.add('attack')
    if 4597 in a:
        block.update(('attack', 'attr'))
    if 648 in b and (not ({914, 4108} & mine or 694 in a)):
        block.add('armor')
    if 789 in a:
        block.add('attr_hit')
    if 828 in a:
        block.add('switch')
    if b & {900, 4639} and (not ({914, 4108} & mine or 694 in a)):
        block.add('armor')
    if 841 in b:
        hints.append('对方下次挨打会回血')
    if b & {116, 743, 801, 875, 4515, 4350}:
        hints.append('对方免疫下次攻击')
        if 875 in b:
            block.add('hard_armor')
        elif not ({914, 4108} & mine or 694 in a):
            block.add('armor')
    if 749 in a:
        hints.append(f"使用属性技后，接下来 {own['buffs']['749'][1]} 回合攻击没用")
    if b & {3933, 3203, 4549}:
        hints.append('对方这回合伤害翻倍')
    if foe['hp'] and foe.get('immune'):
        hints.append('对方免疫控制和降能力')
    if 570 in a:
        add('攻击技能命中效果失效', 'attack_hit')
    if 829 in a or 827 in b:
        add('无法主动换人', 'switch')
    if 582 in b:
        add('攻击技能被封', 'attack')
        if not a & {820, 4586} and 332 not in b:
            block.add('charge_seal')
    if b & {800, 813, 822} and (not b & {116, 801, 875, 4515, 4350}):
        hints.append('对方免疫攻击')
        if not {914, 4108} & set(own.get('unmapped', [])):
            block.add('armor')
    if 582 in a:
        hints.append('对方攻击技能被封')
    if 3004 in a or 85 in a or 425 in a:
        hints.append('对方属性技能被封')
    if 3004 in b:
        hints.append('魂印可能封属')
    passive = foe['hp'] > 0 and (not foe.get('incoming')) and (foe['pet_id'] == 3425 or (foe['pet_id'] == 4676 and own.get('mistike_ban')))
    if passive:
        add('对方在场，属性技无效', 'attr')
    elif 2811 in foe.get('unmapped', []) and foe['hp'] and (not foe.get('incoming')):
        hints.append('可能封属')
    if 2534 in a or 352 in a or 292 in b or (899 in b) or (2797 in b):
        block.add('attr')
    if 861 in b or a & {781, 782}:
        block.add('attr_hit')
    if 332 in b:
        block.add('attack')
    if 860 in a:
        block.add('dead')
    if 712 in a:
        hints.append('攻击后可能封属')
    if foe.get('incoming') or not foe['hp'] or 4462 in b or (4462 in theirs):
        block.difference_update(('attr_hit', 'attack_hit', 'attack'))
    return (list(dict.fromkeys(hints))[:2], block)

def guard(state, opts, legal, moves):
    _, block = restrictions(state)
    if not block:
        return legal
    safe = legal.copy()
    for j, o in enumerate(opts):
        if not legal[0, j]:
            continue
        if o['action_type'] == 'switch':
            safe[0, j] = 'switch' not in block
            continue
        if o['action_type'] == 'skill' and 'stuck' in block:
            safe[0, j] = False
            continue
        meta = moves.get(o.get('skill_id'))
        if not meta:
            continue
        category, pierce, force, compensate = meta
        if force:
            continue
        if category == 4:
            invalid = 'attr_hit' in block
        elif category in (1, 2) and ('dead' in block or ('hard_armor' in block and (not compensate))):
            invalid = True
        elif category in (1, 2):
            invalid = 'attack_hit' in block or ('armor' in block and (not pierce) and (not compensate))
        else:
            continue
        if invalid:
            safe[0, j] = False
    return safe if safe.any() else legal
