from pathlib import Path
from model import load_checkpoint
import ctypes as ct, hashlib, json, os, numpy as np
from env import A, D
from schema21 import BOARD
from foresight import Predictor

class Forecast:

    def __init__(self, pool):
        root = Path(__file__).resolve().parent / 'source'
        ck = load_checkpoint(root / 'backbone/step-00014093.pt')
        assert ck['step'] == 14093
        from model import expanded
        self.net = expanded(pool, ck)
        self.pred = Predictor(pool, self.net, root / 'human')
        self.items = pool.items
        self.z = np.array(json.loads((root.parent / 'calibration.json').read_bytes()))
        self.mix = json.loads((root.parent / os.environ['MIX']).read_text())

    def begin(self, name, me, lib):
        self.a, self.b = (self.mix['a'], self.mix['b'])
        assert self.a > 0 and self.b > 0
        self.last = None
        self.turn = -1
        self.me = me
        self.lib = lib
        lib.alive_forecast.argtypes = [ct.c_void_p, ct.c_int, ct.c_void_p]
        lib.frozen_forecast.argtypes = [ct.c_void_p, ct.c_int, ct.c_int, ct.c_void_p, ct.c_void_p]

    def frozen(self, e, rows):
        x = np.empty((len(rows), e.x.shape[1]), np.float32)
        m = np.empty((len(rows), A), np.uint8)
        for j, i in enumerate(rows):
            f = np.empty(D, np.float32)
            q = np.empty(A, np.uint8)
            if self.lib.frozen_forecast(e.ptr, int(i), self.me, f.ctypes.data, q.ctypes.data) != 1:
                raise ValueError('没有我方当回合公开帧')
            x[j, :D] = f
            m[j] = q
        x[:, D:] = e.x[rows][:, D:]
        x[:, BOARD:BOARD + 19] = e.board[rows, self.me]
        level = e.own_levels[rows, self.me]
        x[:, 174:992:144] = level / 12
        x[:, 175:992:144] = level < 0
        return (x, m)

    def evaluate(self, x, m):
        _, _, features = self.net(x, m.astype(bool), forecast=True)
        z = self.pred(features)
        z['actions'] = self.calibrate(z['actions'].astype(float))
        return [{k: v[i] for k, v in z.items()} for i in range(len(x))]

    def calibrate(self, act):
        c = self.z
        kind = np.stack([act[:, :5].sum(1), act[:, 5:17].sum(1), act[:, 17:23].sum(1), act[:, 23]], 1)
        with np.errstate(divide='ignore', invalid='ignore'):
            l = c[0] * np.log(kind) + np.array([0, c[1], c[2], 0])
            k = np.exp(l - l.max(1, keepdims=True))
            k /= k.sum(1, keepdims=True)
            r = np.where(kind > 0, k / kind, 0)
        return act * np.repeat(r, (5, 12, 6, 1), 1)

    def remember(self, w):
        t = int(w.info[0, 3])
        if w.info[0, 5] or t == self.turn:
            return
        x, m = (w.x[:1], w.mask[:1]) if w.info[0, 1] == self.me else self.frozen(w, np.array([0]))
        self.last = self.evaluate(x, m)[0]
        self.turn = t

    def blend(self, q, lp):
        return self.a * q + self.b * lp

    def reply(self, w, lp):
        return self.blend(self.dist(w, 0, self.last), lp)

    def batch(self, n):
        self.cache = [self.last] * n
        self.turns = np.full(n, -1)

    def observe(self, e, indices):
        valid = indices[(e.info[indices, 5] == 0) & (self.turns[indices] != e.info[indices, 3])]
        if not len(valid):
            return
        x = e.x[valid].copy()
        m = e.mask[valid].copy()
        foe = np.flatnonzero(e.info[valid, 1] != self.me)
        if len(foe):
            x[foe], m[foe] = self.frozen(e, valid[foe])
        unique = {}
        rows = []
        labels = []
        for i in range(len(valid)):
            key = (x[i].tobytes(), m[i].tobytes())
            if key not in unique:
                unique[key] = len(rows)
                rows.append(i)
            labels.append(unique[key])
        results = self.evaluate(x[rows], m[rows])
        for i, k in zip(valid, labels):
            self.cache[i] = results[k]
            self.turns[i] = e.info[i, 3]

    def logits(self, e, i, lp):
        return self.blend(self.dist(e, i, self.cache[i]), lp)

    def dist(self, e, i, prev):
        assert e.info[i, 1] == 1 - self.me
        mask = e.mask[i].astype(bool)
        if mask.sum() == 1:
            return np.where(mask, 0.0, -np.inf)
        if prev is None:
            raise ValueError('预测 缺上一公开决策帧')
        x = e.x[i]
        slots = x[128:992].reshape(6, 144)
        own_slot = round(float(x[3]) * 5)
        skills = np.rint(slots[own_slot, 48:138:18] * 40000).astype(int)
        ids = np.rint(slots[:, 0] * 5000).astype(int)

        def match(keys, p, goal):
            return np.asarray([p[keys == k].sum() if k > 0 else 0.0 for k in goal])
        q = prev['actions']
        if e.info[i, 5]:
            prob = np.zeros(len(mask))
            prob[5:11] = match(prev['slot_ids'], prev['replacement'], ids)
        else:
            hit = (skills[:, None] == prev['move_ids'][None, :]) & (skills[:, None] > 0)
            free = mask[:5] & ~hit.any(1)
            named = match(prev['move_ids'], q[:5], skills) * mask[:5] + free * (np.where(~hit.any(0), q[:5], 0).sum() / max(free.sum(), 1))
            prob = np.concatenate((named, match(prev['slot_ids'], q[5:17], ids), match(prev['item_ids'], q[17:23], self.items), q[23:]))
        prob[~mask] = 0.0
        if not e.info[i, 5]:
            for (l, r), k in zip(((0, 5), (5, 11), (11, 17), (17, 18)), (q[:5].sum(), q[5:17].sum(), q[17:23].sum(), q[23])):
                if k <= 0 or not mask[l:r].any():
                    continue
                if prob[l:r].sum() <= 0:
                    prob[l:r] = mask[l:r]
                prob[l:r] *= k / prob[l:r].sum()
        if not np.isfinite(prob).all() or prob.sum() <= 0:
            raise ValueError('预测 合法动作零质量')
        prob /= prob.sum()
        with np.errstate(divide='ignore'):
            return np.log(prob)
