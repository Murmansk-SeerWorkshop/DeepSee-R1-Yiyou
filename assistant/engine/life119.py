from hud110 import SIDES
ONCE = {3586: '圣战祝福', 3577: '圣光祝福', 3311: '首次复活', 3739: '重生', 4648: '首次保命', 4586: '空元之渎', 3467: '首次保命', 5000: '轮回', 4912: '渐烬保命', 4915: '事象观测'}
from functools import lru_cache

@lru_cache(maxsize=1)
def rider_rules():
    import re, sqlite3, json
    from paths import ENGINE
    with sqlite3.connect((ENGINE / 'scripts/data/processed/seer_unity.sqlite').as_uri() + '?mode=ro', uri=True) as db:
        rows = db.execute('select distinct args from effect_icon where effect_id=2377').fetchall()
        suit = db.execute('select distinct desc from equip where suit_id=447').fetchall()
        cost = db.execute('select side_effect,side_effect_arg from moves where id=38119').fetchone()
    if len(rows) != 1 or len(suit) != 1 or (not cost):
        return None
    a = rows[0][0].split()
    dmg = re.search('攻击后附加(\\d+)点固定伤害，体力高于1/2时效果翻倍', suit[0][0])
    heal = re.search('对手攻击后自身恢复(\\d+)点体力，体力低于1/2时效果翻倍', suit[0][0])
    ids, args = map(json.loads, cost)
    if not (len(a) > 1 and a[1].isdigit() and (int(a[1]) > 0) and dmg and heal and ids and (ids[0] == 2353) and args and (type(args[0]) is int) and (0 < args[0] < 100)):
        return None
    return (int(a[1]), int(dmg[1]), int(heal[1]), args[0])

def fatal_riders(last, entry, truth, rec, side):
    if not last or not entry:
        return False
    foe = next((s for s in SIDES if s != side))
    source = last[foe]
    target = truth[side]
    cap = target.get('max_hp')
    res = target.get('damage_resist')
    receipts = {a.get('side'): a for a in rec.get('results', [])}
    strike = receipts.get(foe, {})
    hit = strike.get('hurt')
    impact = strike.get('impact', {})
    block = impact.get(side, {})
    if not (source['pet_id'] == truth[foe]['pet_id'] == 4766 and rec.get('first') == foe and (source.get('max_hp') == source['hp']) and (source['hp'] > 0) and (truth[foe]['hp'] * 2 > source['hp']) and (strike.get('real_hurt') == 0) and (entry.get('pet_id') == target['pet_id']) and (entry.get('max_hp') == cap) and cap and (type(entry.get('hp')) is int) and (entry['hp'] > 0) and (type(hit) is int) and (hit > 0) and (block.get('shield') == block.get('cover') == 0) and res and (receipts.get(side, {}).get('heal') == 0) and (810 in target.get('visible_buff_ids', [])) and all((any((m.get('id') == 120 and m.get('lv') == 2 for m in s.get('signs', []))) for s in (source, truth[foe])))):
        return False
    buffs = impact.get(foe, {}).get('buff', [])
    parts = {2328, 2329, 2330, 2331}
    defending = {b[0] for b in block.get('buff', []) if b}
    if not (parts <= defending <= parts | {3002, 3003} and parts <= {b[0] for b in buffs if b} and any((a.get('side') == side and a.get('to_pet_id') == target['pet_id'] for a in rec.get('replacements', [])))):
        return False
    frac = [b[2] for b in buffs if len(b) >= 3 and b[0] == 546 and (b[1] > 0)]
    cfg = rider_rules()
    if len(frac) != 1 or type(frac[0]) is not int or frac[0] <= 0 or (not cfg):
        return False
    div, fixed, heal, _ = cfg

    def net(n, r):
        return n - n * r // 100
    pink = net(cap * 2 // div, res[2]) + net(cap // frac[0], res[2])
    return hit + pink + net(2 * fixed, res[1]) >= entry['hp'] + 2 * heal

def fatal_war_counter(last, truth, rec, side):
    if not last or rec.get('replacements'):
        return False
    foe = next((s for s in SIDES if s != side))
    if any((last[s]['pet_id'] != truth[s]['pet_id'] or not last[s]['hp'] for s in SIDES)):
        return False
    strike = next((a for a in rec.get('results', []) if a.get('side') == side), {})
    impact = strike.get('impact', {})
    caster = last[side]
    cap = caster.get('max_hp')
    reflected = strike.get('real_hurt')
    if not (rec.get('first') == foe and truth[foe]['pet_id'] == 4950 and (strike.get('used') == 38119) and any((a.get('side') == foe and a.get('skill_id') == 29466 for a in rec['actions'])) and cap and (cap == truth[side].get('max_hp')) and (caster.get('shield') == 0) and (impact.get(side, {}).get('shield') == 0) and (type(reflected) is int) and (reflected > 0) and (reflected == strike.get('hurt')) and any((b and b[0] == 154 for b in impact.get(foe, {}).get('buff', [])))):
        return False
    cfg = rider_rules()
    return bool(cfg and reflected >= max(1, caster['hp'] - cap * cfg[3] // 100))

def war_blessing(previous, truth, rec, side, hit):
    if not previous or rec.get('replacements') or type(hit) is not int or (hit <= 0):
        return False
    foe = next((s for s in SIDES if s != side))
    actions = rec['actions']
    if len(actions) != 2 or actions[0].get('side') != foe or (not actions[0].get('skill_id')):
        return False
    own = actions[1]
    if own.get('side') != side:
        return False
    if own.get('to_pet_id') == truth[side]['pet_id']:
        entry = own.get('arrival')
        if not entry or entry.get('pet_id') != own['to_pet_id']:
            return False
        hp = entry.get('hp')
        mx = entry.get('max_hp')
        if type(hp) is not int or type(mx) is not int or mx <= 0 or (mx != truth[side].get('max_hp')) or (not 0 < hp - hit < mx // 2) or (truth[side]['hp'] != mx // 2):
            return False
        receipts = {a.get('side'): a for a in rec.get('results', [])}
        impact = receipts.get(foe, {}).get('impact', {}).get(side, {})
        return receipts.get(side, {}).get('heal') == 0 and impact.get('shield') == 0 and (impact.get('cover') == 0)
    if hit >= 280 or own.get('skill_id') != 26057:
        return False
    if any((previous[s]['pet_id'] != truth[s]['pet_id'] or not previous[s]['hp'] for s in SIDES)):
        return False
    mx = truth[side].get('max_hp')
    if not mx or mx != previous[side].get('max_hp'):
        return False
    if truth[side]['hp'] - previous[side]['hp'] <= mx // 2:
        caster = previous[foe]
        cap = caster.get('max_hp')
        shield = caster.get('shield')
        if not (actions[0].get('skill_id') == 34779 and caster['pet_id'] == 4163 and (type(cap) is int) and (cap > 0) and (truth[foe].get('max_hp') == cap) and (type(shield) is int) and (shield > 0) and (truth[foe].get('shield') == shield + cap // 3)):
            return False
    old = previous[foe].get('stages', {})
    now = truth[foe].get('stages', {})
    return len(old) == len(now) == 6 and sum((x > 0 for x in old.values())) > 3 and all((now.get(k) == min(x, 0) for k, x in old.items()))

def war_blessing_seen(previous, truth, rec, side, hit):
    if not previous or rec.get('replacements') or type(hit) is not int or any((a.get('to_pet_id') for a in rec['actions'])) or (previous[side]['pet_id'] != truth[side]['pet_id']):
        return False
    foe = next((s for s in SIDES if s != side))
    own = next((a.get('skill_id') for a in rec['actions'] if a.get('side') == side), None)
    was = previous[side]
    hp = was.get('hp')
    mx = truth[side].get('max_hp')
    if not own or not hp or (not mx) or (mx != was.get('max_hp')):
        return False
    heal = next((a.get('heal') for a in rec.get('results', []) if a.get('side') == side), None)
    if own != 26057:
        return heal == 0 and hp < mx // 2 and (truth[side]['hp'] == mx // 2)
    if previous[foe]['pet_id'] != truth[foe]['pet_id']:
        return False
    old = previous[foe].get('stages', {})
    now = truth[foe].get('stages', {})
    return truth[side]['hp'] - (hp + was.get('shield', 0) - hit) > mx // 2 + 1 and len(old) == len(now) == 6 and (sum((x > 0 for x in old.values())) > 3) and all((now.get(k) == min(x, 0) for k, x in old.items()))

def fatal_reflection(rec, truth, side):
    foe = next((s for s in SIDES if s != side))
    victim = truth[foe]
    cap = truth[side].get('max_hp')
    if not (victim.get('pet_id') == 4950 or (victim.get('pet_id') == 3056 and victim.get('hp') == 0)) or type(cap) is not int or cap <= 0:
        return False
    return any((a.get('side') == side and type(a.get('real_hurt')) is int and (a['real_hurt'] >= cap) and (a['real_hurt'] == a.get('hurt')) for a in rec.get('results', [])))

def reserve_value(raw):
    h = raw.get('reserve_hp')
    if isinstance(h, list) and len(h) == 5 and all((type(n) is int and 0 <= n < 100000 for n in h)) and (h[3] <= h[4]) and (h[4] > 0 or not any(h)):
        return h[3]
    return None

class Lives:

    def __init__(self, battle):
        begin = next((x for x in battle['events'] if x['type'] == 'battle_begin'))
        self.role = {s: 1 if begin[s + '_pet'] == 4950 else 2 for s in SIDES}
        self.seen = {s: {begin[s + '_pet']} for s in SIDES}
        self.used = {}
        self.unclear = set()
        self.reserve = {}
        self.last_turn = None
        self.last_state = None
        self.role_uncertain = set()

    def publish(self, current, state):
        for side, p in state.items():
            if p['pet_id'] != 4950:
                continue
            hp = reserve_value(current[side])
            if hp is None:
                continue
            value = p['published_reserve'] = dict(hp=hp)
            key = (side, 4950)
            if key not in self.role_uncertain and key not in self.unclear and (self.reserve.get(key) == hp):
                value['role'] = self.role[side]

    def warning(self, state):
        return '、'.join((SIDES[s] + '的第二条命没确定' for s, p in state.items() if p.get('hp') and (s, p.get('pet_id')) in self.unclear))

    def settle(self, rec, before, truth, notes):
        last = self.last_state if self.last_turn == rec['turn'] - 1 else None
        self.last_turn, self.last_state = (rec['turn'], truth)
        first = {s for s, p in truth.items() if p['pet_id'] == 3541 and 3541 not in self.seen[s] and any((a.get('side') == s and a.get('to_pet_id') == 3541 for a in rec['actions'] + rec.get('replacements', [])))}
        for side, p in truth.items():
            self.seen[side].add(p['pet_id'])
            pid = p['pet_id']
            if not p['hp'] or (pid != 4950 and pid not in ONCE):
                continue
            raw = rec['state'][side]
            key = (side, pid)
            t = rec['turn']
            signs = {v['id']: v['lv'] for v in p.get('signs', []) if not v.get('engine_mark')}
            buffs = {v['id'] for v in raw.get('buffs', []) if isinstance(v, dict) and 'id' in v}
            if pid == 4950:
                reserve = reserve_value(raw)
                if reserve is not None:
                    swap = any((a.get('side') == side and a.get('skill_id') == 38568 for a in rec['actions']))
                    if swap and self.reserve.get(key, True) and (not any((s != side for s in first))):
                        self.role[side] = 3 - self.role[side]
                    if not reserve and self.reserve.get(key, True):
                        role = raw.get('takeover')
                        if type(role) is int and role in (1, 2) and (role != 3 - self.role[side]):
                            self.role_uncertain.add(key)
                        self.role[side] = role if role in (1, 2) else 3 - self.role[side]
                    self.reserve[key] = reserve
                    self.unclear.discard(key)
                elif 62 in signs and 0 < signs[62] < 3:
                    if self.reserve.get(key, True):
                        self.role[side] = 3 - self.role[side]
                    self.reserve[key] = 0
                elif key not in self.reserve or self.reserve[key]:
                    self.role_uncertain.add(key)
                    self.unclear.add(key)
                    continue
                n = self.reserve[key]
                p['life119'] = dict(spent=not n, role=self.role[side], reserve=n)
                notes.append(SIDES[side] + ('副位 ' + str(n) if n else '副位已空'))
                continue
            previous = before.get(side, {})
            for a in rec.get('replacements', []) + rec['actions']:
                if a.get('side') == side and a.get('to_pet_id') == pid:
                    previous = a.get('arrival') or {}
            if previous.get('pet_id') != pid:
                previous = {}
            hp = previous.get('hp')
            shield = previous.get('shield', 0)
            mx = p.get('max_hp')
            hit = next((a.get('hurt') for a in rec.get('results', []) if a.get('side') in SIDES and a['side'] != side), None)
            lethal = type(hit) is int and type(hp) is int and (hp > 0) and (type(shield) is int) and (hit >= hp + shield) and (hit > 0)
            if pid in (3586, 3577, 4915) and fatal_reflection(rec, truth, side):
                lethal = True
            unspent = {3586: 3021, 3577: 3006, 3739: 3183, 3311: 2688}.get(pid) in buffs
            sure = pid == 3311 and (signs.get(227, 0) >= 100 or 2690 in buffs) or (pid == 3586 and (not unspent) and war_blessing(last, truth, rec, side, hit)) or (pid == 3586 and (not unspent) and war_blessing_seen(last, truth, rec, side, hit)) or (pid == 4648 and mx and (p.get('shield') == p.get('const_shield') == mx)) or (pid == 3577 and hp == 0) or (pid == 4586 and mx and (previous.get('max_hp') == mx + 200)) or (pid in (3577, 4586, 3467) and p['hp'] == 1 and (hp != 1))
            if pid == 4915 and 185 in signs or (pid == 4912 and signs.get(180, 0) > 0):
                unspent = True
            if not unspent and key not in self.used and (not (sure or lethal)):
                if pid == 3577:
                    sure = fatal_riders(last, previous, truth, rec, side)
                elif pid == 3586:
                    sure = fatal_war_counter(last, truth, rec, side)
            if sure or (lethal and (not unspent)):
                self.used.setdefault(key, t)
                self.unclear.discard(key)
            elif key not in self.used:
                if unspent:
                    self.unclear.discard(key)
                elif hp is None or hit is None or (pid == 3577 and (hit or p['hp'] < hp)) or (pid == 3586 and mx and (p['hp'] <= mx // 2) and (hp != p['hp'])):
                    self.unclear.add(key)
            spent = key in self.used
            if key not in self.unclear:
                p['life119'] = dict(spent=spent)
            if key in self.unclear:
                notes.append(SIDES[side] + '的第二条命没确定')
            elif spent:
                notes.append(SIDES[side] + ONCE[pid] + '已用')
            else:
                notes.append(SIDES[side] + ONCE[pid] + '未见触发')
