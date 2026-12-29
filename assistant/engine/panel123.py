from pathlib import Path
import json, math
import lookup123 as lib
WIRE = (5, 0, 2, 1, 3, 4)
SIDES = ('player', 'enemy')

def engine(v):
    return [v[i] for i in (1, 3, 2, 4, 5, 0)]

def integer(x, lo, hi):
    return type(x) is int and lo <= x <= hi

def vector(x, n, lo, hi):
    return isinstance(x, (tuple, list)) and len(x) == n and all((integer(v, lo, hi) for v in x))

def effects(p):
    if 'panel_effects' in p:
        rows = p['panel_effects']
        if not isinstance(rows, list):
            raise ValueError('特性格式')
        out = []
        for row in rows:
            if not isinstance(row, list) or not vector(row, 8 if row and row[0] in (7, 8) else 4, 0, 65535):
                raise ValueError('特性字段')
            out.append(dict(status=row[0], effect_id=row[1], args=row[2:]))
        if p.get('soul_id'):
            out.append(dict(status=5, effect_id=p['soul_id'], args=[]))
        return out
    return p['effects']

def trait(p, status):
    rows = [(e['effect_id'], e['args']) for e in effects(p) if e['status'] == status]
    if len(rows) > 1:
        raise ValueError('多条效果')
    return rows[0] if rows else (0, [])

class Posterior:

    def __init__(self, rows, source):
        self.rows = rows
        self.source = source
        self.select()

    def select(self):
        total = math.fsum((w for v, w in self.rows))
        if not total > 0 or not math.isfinite(total):
            raise ValueError('无有效候选')
        self.rows = [(v, w / total) for v, w in self.rows]

        def median(i):
            s = 0
            for x, w in sorted(((v[i], w) for v, w in self.rows)):
                s += w
                if s >= 0.5:
                    return x
        mid = [median(i) for i in range(6)]
        self.best = min(self.rows, key=lambda r: (sum((abs(a - b) for a, b in zip(r[0], mid))), -r[1]))[0]

class Book:

    def __init__(self, db):
        self.data = json.loads(Path(__file__).with_name('marks.json').read_text(encoding='utf-8'))
        lib.prepare(self.data)
        self.params = lib.parameters()
        self.titles = {}
        for code, *row in db.execute('select id,hp,atk,def,sp_atk,sp_def,spd,target_monster,memo from title_stats'):
            self.titles[code] = row[:7]

    def templates(self, rt, pid, side, players, legacy=False, soul=None):
        pet = rt.pool.cfg['pets'][rt.index[pid]]
        info = players[side]
        title = rt.titles.get(info.get('title_id'), [])
        ti = title[0][0] if len(title) == 1 and title[0][2] in (0, pid) else rt.pool.cfg['titles'][0]['id']
        base = self.params['race'][str(pid)]
        idx = SIDES.index(side)
        for v in pet['variants']:
            cv = v['cultivate']
            ev = [cv['ev'][i] for i in WIRE]
            n = self.params['nature'][str(cv['natureId'])]
            awake = self.params['awake'].get(str(pid))
            race = awake[1] if awake and (v.get('oracle') if legacy else soul == awake[0]) else base
            if legacy:
                raw = [int((2 * x + 31 + ev[j] // 4 + (110 if j == 0 else 5)) * n[j] / 100) for j, x in enumerate(race)]
            else:
                raw = lib.naked(race, cv['natureId'], ev)
            bonuses = self.titles[ti][:6]
            for tier, ids in v['marks'].items():
                if legacy and tier != '280':
                    continue
                marks = [self.mark_vectors[k] for k in ids]
                panel = [x + z + sum((m[j] for m in marks)) + (10 if cv.get('annual') else 0) for j, (x, z) in enumerate(zip(raw, bonuses))]
                panel[0] += 30 * bool(cv.get('guild')) + 20 * bool(cv.get('hpCap20'))
                flat, pct = wear(rt, idx, pid)
                dressed = [(x + flat[i]) * (100 + pct[i]) // 100 for i, x in enumerate(panel)]
                yield (dressed, v['weight'])

    def infer(self, p, cloth, *, reserve=False):
        pid = p['pet_id']
        ev = p['ev']
        nature = p['nature']
        level = p['level']
        dv = p['dv']
        hp = p.get('initial_max_hp', p.get('max_hp'))
        if not (vector(ev, 6, 0, 255) and sum(ev) <= 510 and integer(nature, 0, 24) and integer(dv, 0, 31) and integer(level, 1, 100) and integer(hp, 1, 9999)):
            raise ValueError('培养字段不全')
        fx = effects(p)
        base, _ = lib.panel_base(pid, nature, ev, fx, cloth, dv, level)
        soul = trait(p, 5)[0]
        special = (pid, soul) in ((4995, 2553), (4661, 2260))
        options = lib.lookup_special(self.data, pid, hp, base) if special else lib.lookup(self.data, pid, hp - base[0])
        rows = []
        for mark, ids, w in options:
            if not vector(mark, 6, 0, 999) or not math.isfinite(w) or w <= 0:
                continue
            v = [a + b for a, b in zip(base, mark)]
            observed = v[0] + (v[2] + v[4]) * 15 // 100 if special and pid == 4995 else sum(v) // 2 if special else v[0]
            if observed == hp and vector(v, 6, 1, 9999):
                if reserve and special and (soul == 2553):
                    bonus = observed - v[0]
                    for i in range(1, 5):
                        v[i] += bonus
                v[0] = hp
                rows.append((v, w))
        if not rows:
            return None
        return Posterior(rows, '开场魂印' if special else f'刻印体力{hp - base[0]}')

def wear(rt, side, pid):
    suit, glasses, _ = rt.gear
    worn = set(rt.pool.cfg['suits'][suit[side]]['parts']) if suit[side] >= 0 else set()
    if glasses[side]:
        worn.add(glasses[side])
    flat = [0] * 6
    pct = [0] * 6
    for item, i, value, way, target in rt.wear_stats:
        if item in worn and target in (0, pid):
            (pct if way else flat)[i] += value
    return ([flat[i] for i in WIRE], [pct[i] for i in WIRE])

def strip(rt, pid, v):
    flat, pct = wear(rt, 1, pid)
    return engine([(x * 100 + 99 + pct[i]) // (100 + pct[i]) - flat[i] for i, x in enumerate(v)])

def load(db):
    try:
        book = Book(db)
        motion_book(db, book)
        book.mark_vectors = {}
        for k, t, a, m, e in db.execute('select id,type,arg_json,max_json,extra_json from mintmark where type in (0,3)'):
            vec = json.loads(a if t == 0 else m)
            if len(vec) != 6:
                continue
            extra = json.loads(e or '[]')
            if t and len(extra) == 6:
                vec = [x + y for x, y in zip(vec, extra)]
            book.mark_vectors[k] = vec[5:] + vec[:5]
        return book
    except Exception as exc:
        import sys
        print('面板库不可用', type(exc).__name__, file=sys.stderr)
        return None

def revealed(b):
    exposed = {b['events'][0]['enemy_pet']}
    for r in b['turns']:
        exposed.add(r['state']['enemy']['pet_id'])
        exposed.update((a['to_pet_id'] for a in r.get('replacements', []) + r.get('actions', []) if a.get('side') == 'enemy' and 'to_pet_id' in a))
    p = b.get('_live', {}).get('current', {}).get('enemy', {})
    if p.get('pet_id'):
        exposed.add(p['pet_id'])
    return exposed

class Match:

    def __init__(self, rt, b):
        self.use_damage = not Path(__file__).with_name('disable-red123').exists()
        self.rt = rt
        self.book = rt.book123
        self.players = b['players']
        self.lead = next((e['enemy_pet'] for e in b['events'] if e['type'] == 'battle_begin'))
        self.own = {p['pet_id']: p for p in self.players['player']['pets']}
        self.clothes = {s: self.players[s].get('cloth_ids') for s in SIDES}
        self.defenses = {}
        self.order_speeds = {}
        self.shown = {}
        self.post = {}
        self.notes = {}
        self.refresh(b)

    def own_defense(self, p, panel):
        raw = p['stats']
        try:
            ev = p['ev']
            pid = p['pet_id']
            hp = p.get('initial_max_hp', p['max_hp'])
            if not (vector(ev, 6, 0, 255) and sum(ev) <= 510 and integer(p['dv'], 0, 31) and integer(p['nature'], 0, 24) and integer(p['level'], 1, 100) and integer(hp, 1, 9999)):
                raise ValueError()
            found = lib.complete_defense(self.book.data, pid, hp, raw, p['nature'], ev, effects(p), self.clothes['player'], p['dv'], p['level'])
            vals = {row['defense'] for row in found}
            if len(vals) != 1:
                return f'2503 补防有{len(vals)}种值，保留原防御'
            defense = next(iter(vals))
            if not integer(defense, raw[1], 9999):
                raise ValueError()
            self.defenses[pid] = panel[2] = defense
            return f'2503 五维反解唯一，裸防{raw[1]}，补全{defense}'
        except Exception:
            return '2503 培养信息不全，保留原防御'

    def refresh(self, b):
        if not self.book:
            return
        exposed = revealed(b)
        for p in b['players']['enemy']['pets']:
            pid = p['pet_id']
            if pid in exposed:
                self.shown[pid] = p
        for rec in b['turns']:
            seen = rec['state']['enemy']
            self.shown.setdefault(seen['pet_id'], seen)
        seen = b.get('_live', {}).get('current', {}).get('enemy')
        if seen:
            self.shown.setdefault(seen['pet_id'], seen)

    def estimate(self, pid):
        if pid not in self.shown:
            return None
        if pid in self.post:
            return self.post[pid]
        p = self.shown[pid]
        try:
            q = self.book.infer(p, self.clothes['enemy'], reserve=pid != self.lead)
            if q is None:
                base, _ = lib.panel_base(pid, p['nature'], p['ev'], effects(p), self.clothes['enemy'], p['dv'], p['level'])
                hp = p.get('initial_max_hp', p.get('max_hp'))
                if not vector(base, 6, 1, 9999):
                    raise ValueError()
                base[0] = hp
                q = Posterior([(base, 1)], '无合法刻印解，仅用无刻印基线')
        except Exception:
            try:
                hp = p.get('initial_max_hp', p.get('max_hp'))
                if not integer(hp, 1, 9999):
                    raise ValueError()
                candidates = self.book.templates(self.rt, pid, 'enemy', self.players, soul=p.get('soul_id'))
                v, w = min(candidates, key=lambda pair: (abs(pair[0][0] - hp), -pair[1]))
                q = Posterior([([hp, *v[1:]], 1)], '培养字段缺失，按体力最近模板')
            except Exception:
                self.notes[pid] = '信息缺失，模板不可用'
                return None
        self.post[pid] = q
        self.notes[pid] = q.source
        return q

    def attach(self, d, pid, lead=False):
        if pid in self.shown and (lead or d.get('action_type') == 'switch'):
            idx = self.rt.read_trait(self.shown[pid])
            if idx is not None:
                d['revealed_trait'] = idx
        try:
            q = self.estimate(pid)
            if not q or not vector(q.best, 6, 1, 9999):
                return
            if lead:
                v = strip(self.rt, pid, q.best)
                if vector(v, 6, 1, 9999):
                    d.update(lead_panel=v, lead_dressed=engine(q.best))
            else:
                d['panel123'] = engine(self.project(pid, q))
        except Exception:
            self.notes[pid] = '单条面板不完整'

    def describe(self, state):
        pid = state['enemy']['pet_id']
        q = self.post.get(pid)
        return dict(source=self.notes.get(pid, '无进场字段'), estimate=self.project(pid, q) if q else None, count=len(self.ordered(pid, q)) if q else 0, pet_id=pid)

    def hint(self, state, result):
        try:
            a, b = (state['player'], state['enemy'])
            pid = b['pet_id']
            q = self.post.get(pid)
            if not (a['hp'] and b['hp'] and q and q.source.startswith(('刻印', '开场'))):
                return
            if len(result['hints']) >= 3 or result['unscored']:
                return
            spec = self.shown[pid]
            ev = spec['ev']
            words = [t for t, x in zip(('高体', '高攻', '高防', '高特攻', '高特防', '高速'), ev) if x >= 200]
            mine = self.own[a['pet_id']]['stats'][4]
            speeds = [v[5] for v, w in self.ordered(pid, q)]
            if min(speeds) > mine:
                words.append('面板比你快')
            elif max(speeds) < mine:
                words.append('面板比你慢')
            if words:
                line = '对方' + '，'.join(words)
                result['hints'].append(line)
                result['notice'] = ' · '.join(filter(None, (result.get('notice'), line)))
        except Exception:
            return

    def ordered(self, pid, q):
        allowed = self.order_speeds.get(pid)
        if allowed is None:
            return q.rows
        return [(v, w) for v, w in q.rows if v[5] in allowed]

    def project(self, pid, q):
        if pid not in self.order_speeds or q.best[5] in self.order_speeds[pid]:
            return q.best
        rows = self.ordered(pid, q)
        half = math.fsum((w for v, w in rows)) / 2
        total = 0
        for speed, w in sorted(((v[5], w) for v, w in rows)):
            total += w
            if total >= half:
                return [*q.best[:5], speed]
        raise ValueError('速度候选与面板不一致')

    def speeds(self, pid):
        q = self.post.get(pid)
        if q and q.source.startswith(('开场', '刻印')):
            return sorted({v[5] for v, w in self.ordered(pid, q)})

    def observe_order(self, rec, pre, comparisons):
        if rec.get('first') not in SIDES:
            return
        moves = rec.get('actions', [])
        if len(moves) != 2 or {a.get('side') for a in moves} != set(SIDES):
            return
        if any((not a.get('skill_id') or a.get('not_executed') for a in moves)):
            return
        if any((rec['state'][s]['pet_id'] != pre[s]['pet_id'] for s in SIDES)):
            return
        pid = pre['enemy']['pet_id']
        q = self.post[pid]
        before = self.ordered(pid, q)
        gap = dict(comparisons)
        if any((v[5] not in gap for v, w in before)):
            return
        direction = 1 if rec['first'] == 'player' else -1
        rows = [(v, w) for v, w in before if gap[v[5]] * direction >= 0]
        if not rows:
            return f'先后手冲突 #{pid}，保留全部 {len(before)} 个原候选'
        if len(rows) < len(before):
            old = len(before)
            self.order_speeds[pid] = {v[5] for v, w in rows}
            return f'先后手 #{pid} 速度候选 {old}→{len(rows)}'

    def update(self, rec, pre):
        notes = []
        try:
            pid = rec['state']['enemy']['pet_id']
            q = self.estimate(pid)
            if not q or not q.source.startswith(('开场', '刻印')):
                return [self.notes.get(pid, '无进场候选')]
            own = self.own[rec['state']['player']['pet_id']]
            if not vector(own.get('stats'), 5, 1, 9999):
                return ['我方五维不全']
            base = [own['max_hp'], *own['stats']]
            base[2] = self.defenses.get(own['pet_id'])
            specs = {'player': own, 'enemy': self.shown[pid]}
            for z in rec['results']:
                try:
                    if not z.get('hurt'):
                        continue
                    idx = 0 if z['side'] == 'player' else 1
                    result = impact(self.book, q, [(base, 1.0)], specs, self.clothes, pre, rec, z, idx == 0)
                    notes.append(json.dumps(result, ensure_ascii=False, separators=(',', ':')))
                except Exception:
                    notes.append('单条红伤线索不完整，保留上次结果')
        except Exception:
            notes.append('双方身份或出招前状态缺失')
        return notes

def motion_book(db, book):
    components = {k: set(map(int, ' '.join(json.loads(parts or '[]')).split())) or {k} for k, parts in db.execute('select id,att from skill_types')}
    book.types = {i: components.get(a, {a}) | components.get(b, set()) for i, a, b in db.execute('select id,type,type2 from monsters')}
    fx = {i: (n, txt or '') for i, n, txt in db.execute('select id,args_num,info from effect_info')}
    book.motion = {}
    for i, c, p, ty, ef, args in db.execute('select id,category,power,type_id,side_effect,side_effect_arg from moves where category in (1,2)'):
        try:
            es = json.loads(ef or '[]')
            values = json.loads(args or '[]')
            offset = 0
            rules = {}
            text = ''
            for code in es:
                count, desc = fx.get(code, (0, '未知'))
                text += desc
                rules[code] = values[offset:offset + count]
                offset += count
            book.motion[i] = (c, p, components.get(ty, {ty}), rules, text)
        except (ValueError, TypeError):
            continue
    book.souls = {i: txt or '' for i, txt in db.execute('select effect_id,tips from effect_icon')}
    book.suits = {k: set(json.loads(parts)) for k, parts in db.execute('select id,cloths from suit where id in (387,447,462)')}

def quantiles(rows, col):
    seq = sorted(((v[col], w) for v, w in rows))

    def at(q):
        p = 0
        for x, w in seq:
            p += w
            if p >= q:
                return x
        return x
    return [at(0.05), at(0.95)]

def scale(x):
    if not integer(x, -6, 6):
        raise ValueError()
    return 1 + x / 2 if x >= 0 else 2 / (2 - x)

def inverse(f, y):
    l = 0
    h = 1
    while f(h) <= y and h < 1 << 24:
        h *= 2
    while l + 1 < h:
        m = (l + h) // 2
        if f(m) > y:
            h = m
        else:
            l = m
    return h

def impact(book, post, known, specs, clothes, pre, rec, z, defending):
    actor = z['side']
    victim = 'enemy' if actor == 'player' else 'player'
    pa, pd = (specs[actor], specs[victim])
    used = z['used']
    red = z['hurt']
    if not integer(red, 1, 1000000) or not integer(z['restraint'], 1, 100000):
        raise ValueError()
    cat, power, kind, rules, txt = book.motion[used]
    ai = cat * 2 - 1
    di = ai + 1
    col = di if defending else ai
    known_col = ai if defending else di
    refs = {}
    for v, w in known:
        if not integer(v[known_col], 1, 9999):
            raise ValueError()
        refs[v[known_col]] = refs.get(v[known_col], 0) + w
    a = z['impact'][actor]
    d = z['impact'][victim]
    buffs = lambda s: {v[0]: v[1:] for v in s['buff']}
    ab, db = (buffs(a), buffs(d))
    al = a['lv'][ai - 1]
    dl = d['lv'][di - 1]
    if not (integer(al, -6, 6) and integer(dl, -6, 6) and integer(z['times'], 1, 99)):
        raise ValueError()
    if any((k in rules for k in (195, 494, 486, 2327))):
        dl = min(dl, 0)

    def earlier(side):
        row = (pre or {}).get(side, {})
        return row if row.get('pet_id') == specs[side]['pet_id'] else {}

    def layer(side, n):
        return next((v['lv'] for v in earlier(side).get('signs', []) if v['id'] == n), 0)
    if al < 0 and layer(actor, 130):
        al = max(-al, layer(actor, 130))
    if dl < 0 and layer(victim, 130):
        dl = max(-dl, layer(victim, 130))
    stab = bool(kind & book.types[pa['pet_id']]) or 2490 in rules
    first = actor == rec['first']
    risk = []
    mult = z['times']
    mult_hi = mult
    if 179 in rules and stab:
        power += rules[179][0]
    if 882 in rules:
        power += rules[882][0] * sum((x > 0 for x in a['lv']))
    if 2328 in rules and (not first):
        power = power * (100 + rules[2328][0]) // 100
    power_hi = power
    if 2690 in ab:
        power_hi *= 2
    if 2274 in ab and ab[2274][0] in kind:
        power_hi = power_hi * (100 + ab[2274][1]) // 100
    if 2573 in rules:
        power_hi += 160
        risk.append('雷辰')
    if 1930 in rules:
        step, delta, cap = rules[1930]
        mult_hi = max(mult, cap)
        risk.append('连击次数')
    if '威力' in txt and (not any((i in rules for i in (179, 882, 2573)))):
        risk.append('变威力')
    if any((s in txt for s in ('伤害不低于', '伤害翻倍', '伤害提升', '转化为', '攻击值', '无视伤害', '威力提升', '未知'))):
        risk.append('技能条件')
    if a['status'] or d['status']:
        risk.append('异常')
    if any((k in db for k in (4554, 4066))) or d['cover']:
        risk.append('罩或限伤')
    sid = trait(pa, 5)[0]
    sd = trait(pd, 5)[0]
    if any((t in book.souls.get(sid, '未知') + book.souls.get(sd, '未知') for t in ('伤害', '威力', '能力值', '攻击值', '特攻值', '防御值', '特防值', '未知'))):
        risk.append('魂印条件')
    if any((x not in (2328, 2329, 2330, 2331, 2003, 9, 4464, 169, 2286, 58, 238, 6) for x in ab.keys() | db.keys())):
        risk.append('其他效果')
    crit = z['crit']
    if crit not in (0, 1):
        raise ValueError()
    resist = rec['state'][victim].get('damage_resist')
    cr = resist[0] if vector(resist, 3, 0, 35) else None
    if crit and cr is None:
        risk.append('暴击抗性不明')
    k, args = trait(pa, 1)
    boost = args[1] if k == 65 and args[0] == cat else 0
    hard = db.get(2003, [0])[0]
    pierce = 15 if book.suits[387] <= set(clothes[actor]) else 0
    amp = ab.get(4464, [0])[0] + ab.get(169, [0, 0])[1]
    if 2286 in ab:
        amp += ab[2286][0] + (ab[2286][1] if first else 0)
    if book.suits[462] <= set(clothes[actor]):
        amp += 40 + ab.get(4399, [0])[0]
    amp_hi = amp
    if 2328 in ab:
        amp += 10
        amp_hi += 20
    if 2588 in rules and first:
        amp += rules[2588][3]
        amp_hi += rules[2588][0]
    if sid == 2552 and cat == 1:
        amp_hi += 50
    for code in (410, 904, 4460):
        if code in ab:
            amp_hi += ab[code][1]
    for code in (3933, 4549):
        if code in ab:
            amp_hi += 100
    if 1959 in rules:
        amp_hi += 100
    if 1111 in rules:
        amp_hi += rules[1111][-1]
    if 4434 in ab:
        amp_hi += 100
    if 4593 in ab:
        amp_hi += 50
    if sid == 2509:
        power_hi *= 2
    if sid == 1357:
        amp_hi += 40
    if 2350 in rules:
        risk.append('已损体力保底，不能据此排除防御')
    if 370 in db:
        risk.append('定额减伤')
    reduce = 10 if 2330 in db else 0
    cut = db.get(886, [0, 0])[1] + 60 * (4510 in db) + 50 * (4443 in db or 3020 in db)
    flat = db.get(370, [0, 0])[1]
    if not integer(cut, 0, 100) or not integer(flat, 0, 100000):
        raise ValueError()
    divisor = ab.get(9, [1, 1])[1]
    if not integer(divisor, 1, 100):
        raise ValueError()
    shield = d['shield']
    if not integer(shield, 0, 1000000):
        raise ValueError()
    absorb = 0
    if shield and 1568 not in rules:
        absorb = max(0, shield - z.get('shield_left', 0))
        risk.append('盾差不明')
    audited = rec['turn'] == 1 and first and (sid in (922, 2548)) and (sd == 2471) and (not any((crit, shield, d['cover'], a['status'], d['status'], z['real_hurt'], z.get('extra_hurt'), al, dl))) and (set(rules) <= {1774, 1756, 868, 2611, 781, 794, 882, 2570}) and (set(ab) | set(db) <= {2328, 2329, 2330, 2331, 2003, 2151, 4629}) and (trait(pa, 1)[0] in (0, 65, 151)) and (trait(pd, 1)[0] in (0, 3))
    if audited:
        risk = []
        if 2328 in ab:
            amp = amp_hi
    elif not risk:
        risk = ['规则尚未核清']
    details = dict(recognized=audited, side=actor, skill=used, red=red, col=col, ref=[min(refs), max(refs)], power=[power, power_hi], levels=[al, dl], crit=crit, resist=cr, shield=shield, cover=d['cover'], absorb=absorb, separate=[z['real_hurt'], z.get('extra_hurt')], risk=risk, prior=post.best[col], before=len(post.rows), q0=quantiles(post.rows, col))
    if power <= 0 or 1538 in rules:
        return dict(details, status='无威力公式或借攻', after=len(post.rows), best=post.best[col], q=details['q0'])
    before = earlier(victim)
    lit_bound = used == 38538 and (not defending) and first and (sid == 2548) and (sd == 2378) and (not crit) and (not al) and (not dl) and (not a['status']) and (not d['status']) and (not d['cover']) and (not z['real_hurt']) and (z.get('extra_hurt') == 0) and integer(before.get('hp'), 1, 99999) and (before['hp'] == before.get('max_hp')) and (before.get('shield') == shield) and integer(z.get('shield_left'), 0, shield) and (1885 in rules) and (rules[1885][0] > 2) and (2573 in rules) and (mult == 1) and (book.suits[447] <= set(clothes[victim])) and (book.suits[462] <= set(clothes[actor])) and (set(db) == {2328, 2329, 2330, 2331, 2003}) and (trait(pd, 1)[0] == 3) and (set(ab) <= {4398, 4399, 4400, 4629}) and (ab.get(4398) == [amp]) and (ab.get(4399) == [0]) and (k == 65) and (args[0] == cat) and (len(refs) == 1)

    def finish(n, high):
        if crit:
            n = n * 2 * (100 - (cr if cr is not None else 0 if high else 35)) // 100
        n *= mult_hi if high else mult
        resist_hard = hard
        if high and trait(pd, 1)[0] == 3:
            resist_hard = min(hard, trait(pd, 1)[1][0])
        n = n * (100 - resist_hard) // 100
        n = n * (100 + boost) // 100
        n = n * (100 + (amp_hi if high else amp)) // 100
        n -= n * (reduce if high or audited or lit_bound else 2 * reduce) // 100
        if not high:
            n = max(0, n - n * cut // 100 - flat)
        return n // divisor
    low = inverse(lambda n: finish(n, True), red - 1)
    high = inverse(lambda n: finish(n, False), red + absorb) - 1
    if 2350 in rules:
        low = 0
    factor = 0.84 * scale(al) / scale(dl) / (1 - pierce / 100)
    elem = z['restraint'] / 10000 * (1.5 if stab else 1)

    def typed(atk, df, pw):
        return int((factor * atk / df * pw + 2) * elem)

    def band(atk, df):
        lo = typed(atk, df, power)
        hi = typed(atk, df, power_hi)
        return max(0, min(255, ((high + 1) * 255 - 1) // max(1, lo)) - max(217, (low * 255 + hi - 1) // max(1, hi)) + 1)
    vals = {v[col] for v, w in post.rows}
    likelihood = {v: sum((w * (band(u, v) if defending else band(v, u)) for u, w in refs.items())) / 39 for v in vals}
    if defending:

        def bound(attack, pw, threshold):
            lo = 0
            hi = 1
            while typed(attack, hi, pw) > threshold and hi < 1 << 20:
                hi *= 2
            while lo + 1 < hi:
                mid = (lo + hi) // 2
                if typed(attack, mid, pw) > threshold:
                    lo = mid
                else:
                    hi = mid
            return hi
        details['range'] = [bound(min(refs), power, ((high + 1) * 255 - 1) // 217), bound(max(refs), power_hi, low - 1) - 1] if low > 0 else [bound(min(refs), power, ((high + 1) * 255 - 1) // 217), None]
    supported = [v for v in vals if likelihood[v] > 0]
    details.update(rolled=[low, high], possible=sum((likelihood[v[col]] > 0 for v, w in post.rows)), support=[min(supported), max(supported)] if supported else [])
    if not supported or high < low:
        status = '观察互相矛盾，保留上次结果'
    else:
        uncertain = bool(risk) or len(refs) > 1
        weights = [(v, w * (likelihood[v[col]] + int(uncertain))) for v, w in post.rows if (uncertain or likelihood[v[col]] > 0) and (not lit_bound or typed(v[col], next(iter(refs)), power) * 217 // 255 <= high)]
        updated = Posterior(weights, post.source)
        post.rows, post.best = (updated.rows, updated.best)
        status = '宽区间重加权' if uncertain else '区间求交'
    return dict(details, status=status, after=len(post.rows), best=post.best[col], q=quantiles(post.rows, col))
