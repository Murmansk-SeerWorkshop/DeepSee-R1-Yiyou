import ctypes as ct, os, json, time
from pathlib import Path
import numpy as np
from env import Arena, D, A, probs
from schema21 import BOARD
from inclusion import bench_inclusion
here = Path(__file__).resolve().parent

class Now:
    horizon = 2

    def __init__(self, pool, net, threads):
        self.pool, self.net = (pool, net)
        self.idx = {int(p): j for j, p in enumerate(pool.ids)}
        self.work = Arena(pool, 1, threads)
        self.lib = lib = self.work.lib
        P, I = (ct.c_void_p, ct.c_int)
        lib.read_forecast.restype = lib.branches_forecast.restype = ct.c_char_p
        lib.read_forecast.argtypes = [P, I, I, I]
        lib.branches_forecast.argtypes = [P, P, I, I, ct.c_char_p, P, P, P, P, P, P]
        lib.legal_forecast.argtypes = [P, I, I, P, P]
        lib.legal_forecast.restype = ct.c_char_p
        from predict import Forecast
        self.human = Forecast(pool)
        self.ranges = {}

    def close(self):
        self.work.close()

    def draw(self, a, board, n, rng, title):
        s = a['me']
        o = 1 - s
        p = self.pool
        me = [x['id'] for x in a['own']]
        order = a['order'] = [a['slot']] + [i for i in range(6) if i != a['slot']]
        active = a['current'][o]['pet_id']
        seen = {v['id']: v for v in a['seen']}
        if 'public_pool' in a:
            pool = a.pop('public_pool')
            if len(set(pool)) != len(pool) or len(pool) < 6 or active not in seen or not seen.keys() <= set(pool):
                raise ValueError('公开露面记录与可出战名额冲突')
            free = [k for k in pool if k not in seen]
        else:
            chances = bench_inclusion(dict(bag=board[s, 7:], bans=board[s, 4:7], pid=active, hp={k: v['hp'] for k, v in seen.items()}))
            free = [k for k, val in chances.items() if val and k not in seen]
        shown = [active] + [k for k in seen if k != active]
        free_rows = np.array(free, dtype=int)[rng.random((n, len(free))).argsort(1)[:, :6 - len(shown)]]
        names = np.column_stack([np.tile(shown, (n, 1)), free_rows])
        roster = np.empty((n, 2, 6), int)
        roster[:, s] = [self.idx[me[i]] for i in order]
        roster[:, o] = np.array([[self.idx[k] for k in row] for row in names])
        levels = p.rules.membership[p.rules.labels]
        t, _ = p.deal(rng, n, roster, np.tile(levels, (n, 1)), training=True)
        plan = t[:, :, :105].copy()
        plan[:, s, :96:16] = [a['own'][i]['index'] for i in order]
        if list(p.pet_ids[plan[0, s, :96:16]]) != [me[i] for i in order]:
            raise ValueError('己方配置与实况身份不符')
        for j, v in enumerate(a['equipment']):
            plan[:, j, 96:98] = (v['suit'], v['lens'])
            plan[:, j, 99:105] = v['stock']
        nt = len(p.tiers)
        stride = nt * len(p.cfg['titles'])
        at = next((i for i, v in enumerate(p.cfg['titles']) if v['id'] == title))
        ent = plan[:, o, :96:16]
        ent[:] = ent // stride * stride + at * nt + ent % nt
        for j, k in enumerate(shown):
            v = seen[k]
            known = set(v['moves']) | set(map(int, v.get('pp', {})))
            opts = [(u, w) for u, w in p.choices[self.idx[k]] if known <= set(p.entries[u]['skills'])]
            if not opts:
                choices = p.choices[self.idx[k]]

                def overlap(u):
                    return len(known.intersection(p.entries[u]['skills']))
                most = max((overlap(u) for u, w in choices if w > 0))
                opts = [(u, w) for u, w in choices if w > 0 and overlap(u) == most]
                v['fill'] = j
            base, w = zip(*opts)
            ent[:, j] = rng.choice(base, n, p=probs(w)) + ent[:, j] % stride
        return (plan, levels, roster)

    def forward(self, e, ix):
        l, v = self.net(e.x[ix], e.mask[ix].astype(bool), log=True)
        return (l.astype(float), v.reshape(-1))

    def run(self, src, row, s, board, actions, base, n, rng, title, *, hud=False, history=None, live=None, budget=3.0, multiplier=1.96, matrix=False):
        start = time.perf_counter()
        a = json.loads(self.lib.read_forecast(src.ptr, row, s, int(hud)))
        if 'error' in a:
            raise ValueError(a['error'])
        if self.pool is not src.pool:
            old_stride = len(src.pool.tiers) * len(src.pool.cfg['titles'])
            new_stride = len(self.pool.tiers) * len(self.pool.cfg['titles'])
            for v in a['own']:
                family, offset = divmod(v['index'], old_stride)
                v['index'] = family * new_stride + offset
        if hud:
            if live is not None:
                a['buffs'] = live
                a['bindings'] = self.bindings
        else:
            for v in a['seen']:
                rec = history[v['id']]
                v.update(max_hp=rec['max_hp'], hp=round(v['fraction'] * rec['max_hp']))
        plan, level, roster = self.draw(a, board, n, rng, title)
        keys = np.tile(np.arange(n), len(actions))
        N = len(keys)
        worlds, future = rng.choice(2 ** 32, 2 * n, replace=False).astype(np.uint32).reshape(2, n)
        world, seed = (worlds[keys], future[keys])
        pack = np.ascontiguousarray(plan[keys], np.int32)
        action = np.repeat([5 + a['order'].index(v - 5) if 5 <= v < 11 else v for v in actions], n)
        e = self.work
        e.n = N
        e.unknown.clear()
        e.base = np.empty((N, D), np.float32)
        e.x = np.empty((N, src.x.shape[1]), np.float32)
        e.info = np.empty((N, 20), np.int32)
        e.mask = np.empty((N, A), np.uint8)
        e.board = np.broadcast_to(board, (N, 2, 19))
        e.own_levels = level[roster[keys]]
        e.x[:, D:] = self.pool.rules.public(np.broadcast_to(level, (N, len(level))))
        err = self.lib.branches_forecast(e.ptr, src.ptr, row, N, json.dumps(a).encode(), *[v.ctypes.data for v in (pack, world, seed, e.base, e.mask, e.info)])
        if err:
            raise ValueError(err.decode())
        e.x[:, :D] = e.base
        ix = np.arange(N)
        who = e.info[:, 1]
        e.x[:, BOARD:BOARD + 19] = board[who]
        e.x[:, 174:992:144] = e.own_levels[ix, who] / 12
        e.x[:, 175:992:144] = e.own_levels[ix, who] < 0
        done = np.zeros(N, bool)
        q = np.full(N, np.nan)
        legal = np.zeros(A, np.uint8)
        for k in self.root_actions if hud else ():
            legal[5 + a['order'].index(k - 5) if 5 <= k < 11 else k] = 1

        def authorize(indices):
            if not hud or not len(indices):
                return
            rows = np.ascontiguousarray(indices, np.int32)
            err = self.lib.legal_forecast(e.ptr, s, len(rows), rows.ctypes.data, legal.ctypes.data)
            if err:
                raise ValueError(err.decode())
            e.mask[rows] = legal
        authorize(np.flatnonzero((who == s) & (e.info[:, 0] == 0)))
        self.human.batch(N)
        for step in range(40):
            if (e.info[:, 0] >= 2).any():
                raise ValueError('分支异常')
            end = np.flatnonzero(np.isnan(q) & (e.info[:, 0] == 1))
            winner = e.info[end, 2]
            q[end] = np.where(winner < 0, 0.5, winner == s)
            ids = np.flatnonzero(np.isnan(q))
            if not len(ids):
                break
            if step:
                authorize(ids[(e.info[ids, 1] == s) & ~done[ids]])
            self.human.observe(e, ids)
            pick = (e.info[ids, 1] == s) & ~done[ids]
            fixed = ids[pick]
            others = ids[~pick]
            acts = np.zeros(N, np.int32)
            acts[fixed] = action[fixed]
            if not e.mask[fixed, acts[fixed]].all():
                raise ValueError(('分支拒绝现场合法动作', np.unique(acts[fixed][~e.mask[fixed, acts[fixed]].astype(bool)]).tolist()))
            done[fixed] = True
            if len(others):
                lp, value = self.forward(e, others)
                stop = (e.info[others, 3] - a['turn'] >= self.horizon) & done[others]
                own = e.info[others, 1] == s
                q[others[stop]] = (1 + np.where(own, value, -value)[stop]) / 2
                e.info[others[stop], 0] = 1
                for h in np.flatnonzero(~stop & ~own):
                    lp[h] = self.human.logits(e, others[h], lp[h])
                acts[others] = (lp + rng.gumbel(size=(n, A))[keys[others]]).argmax(1)
            if np.isfinite(q).all():
                break
            e.step(acts)
            if (e.info[:, 12] != 0).any():
                raise ValueError('重选，分支未完整执行')
        if not done.all() or not np.isfinite(q).all():
            raise ValueError('分支不完整')
        val = q.reshape(-1, n)
        dt = time.perf_counter() - start
        if matrix:
            return (val, dt)
        return self.finish(actions, base, val, dt, multiplier, budget)

    @staticmethod
    def finish(actions, base, val, dt, multiplier, budget=3.0):
        n = val.shape[1]
        N = val.size
        mean = val.mean(1)
        best = int(mean.argmax())
        diff = val[best] - val[actions.index(base)]
        se = float(diff.std(ddof=1) / np.sqrt(n))
        selected = actions[best] if dt <= budget and diff.mean() > multiplier * se else base
        return dict(seconds=dt, base=int(base), raw=int(actions[best]), final=int(selected), delta=float(diff.mean()), se=se, errors={str(k): float((v - val[actions.index(base)]).std(ddof=1) / np.sqrt(n)) for k, v in zip(actions, val)}, scores={str(k): float(v) for k, v in zip(actions, mean)}, particles=n, branches=N)
