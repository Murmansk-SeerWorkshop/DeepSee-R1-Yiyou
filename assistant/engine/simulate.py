from concurrent.futures import ThreadPoolExecutor
import argparse, copy, hashlib, json, os, queue, sqlite3, sys, threading, time
os.environ['MIX'] = 'mix.json'
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE / 'ponder'), str(HERE / 'ponder/see')]
ROOT = HERE.parent
REL = ROOT / (ROOT / 'active').read_text(encoding='utf-8-sig').strip()
sys.path[:0] = [str(HERE), str(REL / 'see')]
dll_dirs = [os.add_dll_directory(str(v)) for v in [REL / 'build', ROOT / 'runtime']]
from model import load_checkpoint
import numpy as np
import advise, hud110, policy
from env import Pool, Arena, probs
from paths import ENGINE
from pick import Now
from branches import Now as Equal
from reviewer import key, roster_skip
for name in ('SIDES', 'require', 'number', 'elapsed', 'action'):
    setattr(advise, name, getattr(policy, name))
advise.append = advise.finish = lambda *a, **k: None

class Moved(Exception):
    pass

class Used:

    def __init__(self, lib):
        self.lib = lib
        self.disclosed = {}

    def __getattr__(self, name):
        return getattr(self.lib, name)

    def read_forecast(self, *args):
        a = json.loads(self.lib.read_forecast(*args))
        self.turn = a.get('turn')
        for v in a.get('seen', []):
            shown = set(map(str, v['moves']))
            v['pp'] = {k: n for k, n in self.disclosed.get(v['id'], {}).items() if k in shown}
            if v.get('max_hp') == 0:
                del v['max_hp']
        return json.dumps(a).encode()

class Hud(Equal):

    def run(self, src, row, s, board, actions, base, n, rng, title, **k):
        values, dt = super().run(src, row, s, board, actions, base, n, rng, title, hud=True, live=self.live, **k)
        if self.first:
            self.first(actions, values, dt)
        self.first = None
        return (values, dt)

    def forward(self, e, ix):
        if self.stale():
            raise Moved
        if not self.foe:
            return super().forward(e, ix)
        foe = (e.info[ix, 1] != self.human.me) & ~self.late(e, ix)
        logits = np.zeros((len(ix), e.mask.shape[1]))
        values = np.full(len(ix), np.nan, np.float32)
        if not foe.all():
            logits[~foe], values[~foe] = super().forward(e, ix[~foe])
        if foe.any():
            logits[foe] = self.foe(e.x[ix[foe]], e.mask[ix[foe]].astype(bool), log=True)[0]
        return (logits, values)

    def late(self, e, ix):
        return e.info[ix, 3] - self.lib.turn >= self.horizon

def available_cpus():
    import ctypes as c
    mask = c.c_size_t()
    system = c.c_size_t()
    if not c.windll.kernel32.GetProcessAffinityMask(c.c_void_p(-1), c.byref(mask), c.byref(system)):
        raise c.WinError()
    return [i for i in range(mask.value.bit_length()) if mask.value & 1 << i]

def accelerate(net, step, threads):
    import onnxruntime_pybind11_state as ort
    opts = ort.SessionOptions()
    opts.intra_op_num_threads = threads
    opts.inter_op_num_threads = 1
    opts.add_session_config_entry('session.intra_op.allow_spinning', '0')
    opts.enable_cpu_mem_arena = False
    import base64
    template = json.loads((HERE / 'ponder/encoder.json').read_bytes())
    graph = bytearray()
    for prefix, key in template['graph']:
        graph.extend(base64.b64decode(prefix, validate=True))
        if key is not None:
            graph.extend(net.w[key].T.tobytes())
    if hashlib.sha256(graph).hexdigest() != template[str(step)]:
        raise ValueError('推演编码器损坏')
    sess = ort.InferenceSession(opts, bytes(graph), False, False)
    sess.initialize_session(['CPUExecutionProvider'], [{}], set())
    output = sess.outputs_meta[0].name
    net.encode = lambda x: sess.run([output], {'tokens': np.ascontiguousarray(x, dtype=np.float32)}, None)[0]

class Live(Now, Hud):
    table = {}

    def draw(self, a, board, n, rng, title):
        if any(k not in self.idx for k in board[a['me'], 7:]):
            a['public_pool'] = self.public_pool
            a['seen'] = [v for v in a['seen'] if v['id'] in self.idx]
        plan, levels, roster = super().draw(a, board, n, rng, title)
        rows = plan[:, :, :96:16]
        need = set(np.unique(rows).tolist())
        if not need <= self.table.keys():
            p = self.pool
            tiers = len(p.tiers)
            at = next((i for i, v in enumerate(p.cfg['titles']) if v['id'] == title)) * tiers
            need |= {u + at + t for k in board[a['me'], 7:].tolist() if k in self.idx for u, _ in p.choices[self.idx[k]] for t in range(tiers)}
            view = copy.copy(p)
            view.entries = [p.entries[i] for i in sorted(need)]
            old, self.work = (self.work, Arena(view, 1, self.threads))
            old.close()
            self.table = {v: i for i, v in enumerate(sorted(need))}
        rows[:] = np.vectorize(self.table.__getitem__)(rows)
        return (plan, levels, roster)

class Side:

    def __init__(self, logs, config):
        cores = len(available_cpus())
        config['threads'] = min(config['thread_limit'], max(1, cores - 1))
        self.config = config
        self.lines = queue.Queue()
        self.newest = 0
        threading.Thread(target=self.listen, daemon=True).start()
        rt = self.rt = policy.Runtime()
        self.logs = Path(logs)
        rt.reserve151 = advise.Reserve151(rt)
        rt.reserve151.blank.result()
        with sqlite3.connect((ENGINE / 'scripts/data/processed/seer_unity.sqlite').as_uri() + '?mode=ro', uri=True) as db:
            hud110.catalog(db)
        self.branch = ThreadPoolExecutor(1)
        self.work = self.branch.submit(Live, rt.pool, rt.net, config['threads']).result()
        self.work.lib = Used(self.work.lib)
        self.work.foe = rt.net
        threads = min(config['threads'], max(1, len(available_cpus()) - 1))
        for net, step in ((rt.net, rt.version['step']), (self.work.human.net, self.work.human.net.step)):
            accelerate(net, step, threads)
        self.work.threads = config['threads']
        self.work.stale = lambda: self.newest != self.serial
        human, observe = (self.work.human, self.work.human.observe)
        human.observe = lambda e, ix: observe(e, ix[~self.work.late(e, ix)])
        self.gate = json.loads((HERE / 'ponder/gate.json').read_bytes())['multiplier']
        self.titles = [t['id'] for t in rt.pool.cfg['titles']]
        self.watch()
        self.fresh()

    def fresh(self):
        self.session = advise.Session(self.rt, self.logs)
        self.session.write = self.write
        self.battle = self.frame = self.seen = self.raw = self.rules = self.extra = None

    def listen(self):
        for line in sys.stdin.buffer:
            self.newest += 1
            self.lines.put((self.newest, line))
        os._exit(0)

    def watch(self):
        rt = self.rt
        frame, call, shortlist, decorate = (rt.frame, rt.call, hud110.shortlist, hud110.decorate)

        def framed(*a, **k):
            x, legal, opts = frame(*a, **k)
            self.seen = (x.copy(), legal.copy())
            return (x, legal, opts)

        def public_entry(pid):
            if pid not in self.history_draws:
                target = pid if pid in rt.index else rt.similar(pid)
                options, weights = zip(*rt.pool.choices[rt.index[target]])
                stream = np.random.SeedSequence(self.public_id, spawn_key=(pid,))
                variant = np.random.default_rng(stream).choice(options, p=probs(weights))
                tier = rt.entry(target) % len(rt.pool.tiers)
                self.history_draws[pid] = int(variant) + tier
            return self.history_draws[pid]

        def synced(**request):
            if 'start' in request:
                self.history_draws = {}
                start = dict(request['start'])
                start['seed'] = int(np.random.SeedSequence(self.public_id).generate_state(1)[0])
                start['foe'] = public_entry(start['real_lead'])
                start.pop('lead_ev', None)
                request['start'] = start
            for cmd in (request.get('play', {}).get('enemy'), request.get('state', {}).get('enemy', {}).get('align')):
                if cmd and 'entry' in cmd:
                    cmd['entry'] = public_entry(cmd['to_pet_id'])
                    cmd.pop('ev', None)
            answer = call(**request)
            if 'start' in request:
                self.work.bindings = request['start']['bindings']
            if request.get('live') and 'state' in request:
                fields = ('pet_id', 'hp', 'buffs', 'unmapped', 'visible_buff_ids', 'expired_buffs', 'spent_immunity', 'public_drones', 'signs', 'published_reserve', 'round_drain', 'life119', 'public_lei_lit', 'public_lei_clear', 'public_lei_paralysis', 'public_loki_layers')
                self.work.live = {}
                self.work.lib.disclosed.clear()
                for side in policy.SIDES:
                    pet = request['state'][side]
                    self.work.live[side] = {k: pet[k] for k in fields if k in pet}
                    if pet.get('unmapped'):
                        print('推演保留未识别效果', side, pet['pet_id'], pet['unmapped'], file=sys.stderr, flush=True)
                    if side == 'enemy' and 'shown_pp' in pet:
                        self.work.lib.disclosed[pet['pet_id']] = {str(q['id']): q['pp'] for q in pet['shown_pp']}
            return answer

        def short(result, state, blocks, history, skip=()):
            self.rules = (state, skip)
            return shortlist(result, state, blocks, history, skip)

        def decorated(result, entries, current, state, left, blocked, excluded):
            self.extra = (left, current, blocked)
            return decorate(result, entries, current, state, left, blocked, excluded)
        rt.frame, rt.call, hud110.shortlist, hud110.decorate = (framed, synced, short, decorated)

    def write(self, kind, turn, **k):
        if kind == 'advice':
            self.raw = k.get('raw_policy')

    def follow(self, line):
        obj = json.loads(line)
        if 'battle_id' in obj and 'turns' in obj:
            obj = dict(type='battle_snapshot', battle=obj)
        for p in (obj.get('battle') or {}).get('players', {}).get('enemy', {}).get('pets', []):
            p.pop('ev', None)
        self.reply = None
        self.rules = self.extra = self.seen = self.raw = None
        if 'battle' in obj:
            self.public_id = obj['battle']['battle_id']
        self.reply = self.session.process(obj)
        battle = (obj.get('battle') or {}).get('battle_id')
        if battle is not None and battle != self.battle:
            self.battle = battle
            self.frame = None
        self.obj = obj
        if self.reply.get('phase') == 'fight' and 'simulated' not in self.reply and self.seen:
            self.frame = self.seen

    def title(self):
        code = self.obj['battle']['players']['enemy'].get('title_id')
        rows = self.rt.titles.get(code, [])
        if len(rows) != 1:
            raise ValueError('对方称号没读到或不唯一')
        found = rows[0][0]
        if found not in self.titles:
            cfg = copy.deepcopy(self.rt.pool.cfg)
            with sqlite3.connect((ENGINE / 'scripts/data/processed/seer_unity.sqlite').as_uri() + '?mode=ro', uri=True) as db:
                name, *stats = db.execute('select name,atk,sp_atk,def,sp_def,spd,hp from title_stats where id=?', (found,)).fetchone()
            cfg['titles'].append(dict(id=found, name=name, weight=0, stats=stats))
            self.work.pool = Pool(cfg)
            self.work.table = {}
            self.titles = [t['id'] for t in cfg['titles']]
        return found

    def slots(self, legal):
        skills = [h['id'] for h in self.session.pre['player']['skills']]
        rt = self.rt
        if len(skills) != 5:
            raise ValueError('我方招式不是五格')

        def slot(a):
            kind = a['action_type']
            if kind == 'skill':
                if skills.count(a['skill_id']) != 1:
                    raise ValueError('同名招分不清是哪一格')
                return skills.index(a['skill_id'])
            if kind == 'switch':
                return 5 + rt.mine.index(a['to_pet_id'])
            if kind == 'item':
                return 11 + rt.pool.items.index(a['item_id'])
            if kind == 'pass':
                return 17
            raise ValueError('未知动作')
        return {slot(a): a for a in legal}

    def refused(self, a):
        if a['action_type'] == 'pass':
            return '推演想空过，按小窗规则不换'
        if self.rules is None:
            return None
        state, skip = self.rules
        if hud110.empty_item(a, state['player']):
            return '推演想用空药，按小窗规则不换'
        if a.get('skill_id') in skip:
            return '推演想用的招点了没用，按小窗规则不换'

    def covered(self, action):
        mid = action.get('skill_id')
        if mid not in hud110.moves or hud110.moves[mid][0] != 4:
            return
        active = self.work.live
        hits = []
        for effect, _, args in hud110.effects(mid):
            if effect == 191:
                side, icon = ('player', '58')
            elif effect == 663:
                side, icon = ('player', '154')
            elif effect == 1165:
                side, icon = ('enemy', '712')
            else:
                continue
            buff = active[side].get('buffs', {}).get(icon)
            if not buff or buff[0] < self.work.horizon:
                return
            left, params = buff
            if effect == 663 and params != args[1:]:
                return
            if effect == 1165 and [params] != args[1:]:
                return
            hits.append((effect, side, icon, left))
        effects = {e for e, *_ in hits}
        if 191 in effects and effects.intersection({663, 1165}):
            return [dict(side=side, icon=int(icon), remaining=n) for e, side, icon, n in hits]

    def pack(self, stage, actions, options, base, result):
        final = result['final']
        why = self.refused(options[final]) if final != base else '推演也选原首推' if result['raw'] == base else '领先不够门槛'
        row = dict(stage=stage, at=time.monotonic(), sim_seconds=result['seconds'], change=final != base and (not why), why=why, raw=options[result['raw']], delta=result['delta'], se=result['se'], paired=result['paired'], particles=result['particles'], branches=result['branches'], mix=[self.work.human.a, self.work.human.b], blind='simulated' in self.reply, scores=[dict(options[a], score=result['scores'][str(a)], se=result['errors'][str(a)], used=u) for a, u in zip(actions, result['used'])])
        for entry in row['scores']:
            windows = self.covered(entry)
            if not windows:
                continue
            if key(entry) == key(options[base]):
                continue
            entry['covered'] = windows
            cause = '反弹和对方出招触发的效果仍覆盖推演期，保留原首推'
            if any((w['side'] == 'enemy' for w in windows)) and self.work.live['enemy'].get('hp') == 0:
                entry['expires_on_switch'] = [w for w in windows if w['side'] == 'enemy']
                cause = '我方反弹仍覆盖推演期，旧目标的效果随换人消失，保留原首推'
            entry['no_override'] = cause
            if key(entry) == key(options[final]) and final != base:
                row['why'] = cause
                row['change'] = False
                entry['blocked_delta'] = result['delta']
                print('推演不改推', self.public_id, self.reply['turn'], stage, entry['skill_id'], entry.get('label'), '相对原首推分差', result['delta'], cause, windows, file=sys.stderr, flush=True)
        if row['change']:
            move = dict(next((a for a in self.raw if key(a) == key(options[final]))))
            left, current, blocked = self.extra
            if move.get('item_id') in left:
                move['remaining'] = left[move['item_id']]
            move['effect'] = hud110.consequence(move, current, blocked)
            row['move'] = move
        return row

    def ask(self, q, send):
        reply = self.reply
        if not reply or not reply.get('top') or list(map(key, reply['legal'])) != list(map(key, q['legal'])):
            raise ValueError('后台和小窗的可选动作不同')
        options = self.slots(reply['legal'])
        actions = sorted(options)
        self.work.root_actions = actions
        if len(actions) < 2:
            raise ValueError('只有一手可选')
        board, bag = (self.session.board, (self.session.candidates or {}).get('own'))
        if not board or not bag or len(bag) != 12:
            raise ValueError('缺双方完整名单和禁选')
        reason = roster_skip(self.session)
        if reason:
            raise ValueError(reason)
        self.work.public_pool = [k for k in self.session.candidates['other'] if k in self.rt.trained]
        board = np.array([board, [1, *board[4:7], *board[1:4], *bag]], np.int32)
        base = next((k for k, a in options.items() if key(a) == key(q['top'])))
        title = self.title()
        human = self.work.human
        human.begin('external', 0, self.work.lib.lib)
        if self.frame:
            human.last = human.evaluate(self.frame[0], self.frame[1].astype(np.uint8))[0]
        n = self.config['particles']
        rng = np.random.default_rng([self.config['seed_prefix'], self.obj['battle']['battle_id'], reply['turn']])

        def first(acts, values, dt):
            if len(acts) < 3:
                return
            send(self.pack(1, actions, options, base, Now.finish(actions, base, (values, np.arange(len(acts)), values), dt, self.gate)))
        self.work.first = first
        result = self.work.run(self.rt.arena, 0, 0, board, actions, base, n, rng, title, history=None, multiplier=self.gate)
        send(self.pack(2, actions, options, base, result))

    def loop(self):
        broken = None
        print('{"token":0}', flush=True)
        while True:
            self.serial, line = self.lines.get()
            q = json.loads(line)
            if q.get('type') != 'reviewer':
                try:
                    self.follow(line)
                    broken = None
                except Exception as e:
                    broken = repr(e)
                continue

            def send(row):
                print(json.dumps(dict(row, token=q['token']), ensure_ascii=False, allow_nan=False), flush=True)
            if self.newest != self.serial:
                send({})
                continue
            try:
                if broken:
                    raise ValueError(broken)
                self.branch.submit(self.ask, q, send).result()
            except Moved:
                send({})
            except Exception as e:
                import traceback
                traceback.print_exc()
                send(dict(error=str(e) if type(e) is ValueError and len(e.args) == 1 and isinstance(e.args[0], str) else repr(e), at=time.monotonic()))
if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--logs', required=True)
    parser.add_argument('--config', required=True)
    args = parser.parse_args()
    Side(args.logs, json.loads(args.config)).loop()
