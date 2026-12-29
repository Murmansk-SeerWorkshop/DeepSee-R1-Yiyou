from pathlib import Path
import json, numpy as np
from model import load_checkpoint, silu, softmax
from view import Public
from rank import factors, ranking

def conditional(x):
    den = x.sum(1, keepdims=True)
    return x / np.where(den > 0, den, 1)

def probability(x):
    empty = np.isneginf(x).all(1, keepdims=True)
    return np.where(empty, 0, softmax(np.where(empty, 0, x.astype(float))))

class Predictor:

    def __init__(self, pool, net, folder):
        self.book = Public(pool)
        self.net = net
        state = load_checkpoint(folder / 'head.pt')
        self.w = state['head']
        self.widths = state['widths']
        self.coeff = json.loads((folder / 'ranking.json').read_bytes())
        spec = json.loads((folder / 'items.json').read_bytes())
        if spec['ids'] != pool.items or sum(spec['counts']) <= 0:
            raise ValueError('药品表与模型不符')
        self.items = np.array(spec['counts'], float)
        self.item_ids = np.array(spec['ids'])
        self.index = {k: {v: i for i, v in enumerate(net.vocab[k])} for k in ('moves', 'pets')}

    def head(self, rows, field):
        n = len(rows)
        mf = np.zeros((n, 5, 11), np.float32)
        sf = np.zeros((n, 12, 4), np.float32)
        valid = np.zeros((n, 17), bool)
        for j, r in enumerate(rows):
            moves = r['moves']
            if moves:
                mf[j, :len(moves)] = r['mf']
            for k, v in enumerate(r['sf']):
                if v is not None:
                    sf[j, k] = v
            valid[j, :len(moves)] = [m not in r['denied'] and str(m) not in r['denied'] for m in moves]
            valid[j, 5:] = [p in r['allowed'] for p in r['bag']]

        def embed(ids, k, f):
            ix = np.array([[self.index[k].get(v, 0) for v in row] for row in ids])
            vec = self.net.w[k + '.weight'][ix]
            return np.concatenate((vec / np.maximum(np.linalg.norm(vec, axis=-1, keepdims=True), 1e-12), f), 2)
        mi = np.array([r['moves'] + [0] * (5 - len(r['moves'])) for r in rows])
        si = np.array([r['bag'] for r in rows])
        x = np.concatenate((field, np.array([r['extra'] for r in rows], np.float32)), 1)
        m = embed(mi, 'moves', mf)
        s = embed(si, 'pets', sf)
        if list(self.widths) != [z.shape[-1] for z in (x, m, s)]:
            raise ValueError('预测头形状不符')

        def layer(k, x):
            return x @ self.w[k + '.weight'].T + self.w[k + '.bias']
        z = silu(layer('field.0', x))
        q = layer('queries', z).reshape(-1, 3, 48)
        a = silu(layer('move.0', m))
        b = silu(layer('slot.0', s))
        move = (a * q[:, 0:1]).sum(2) + layer('skill_bias', m).squeeze(2)
        slots = (b @ q[:, 1:].transpose(0, 2, 1) + layer('bias', s)).transpose(0, 2, 1)
        ma, sa = (valid[:, :5], valid[:, 5:])
        ok = np.stack((ma.any(1), sa.any(1) & np.array(['switch' not in r['block'] for r in rows])), 1)
        kind = layer('kind', z)
        kind[:, :2][~ok] = -np.inf
        return (mi, si, probability(kind), probability(np.where(ma, move, -np.inf)), probability(np.where(sa, slots[:, 0], -np.inf)), probability(np.where(sa, slots[:, 1], -np.inf)))

    def __call__(self, features):
        field, _, raw = features
        rows = [self.book.read(v) for v in raw]
        if any((len(r['bag']) != 12 or not any(r['bag']) for r in rows)):
            raise ValueError('没有公开禁选名单')
        mi, si, kind, move, swap, refill = self.head(rows, field)
        for j, r in enumerate(rows):
            for branch, p in ((1, swap), (4, refill)):
                slot = 'slots' if branch == 1 else 'replacement'
                view = dict(r, death=branch == 4, down=r['pid'], rate={str(m): v[2] for m, v in zip(r['bag'], r['sf']) if m}, hp={str(k): v for k, v in r['hp'].items()}, self={slot: {str(m): float(v) for m, v in zip(r['bag'], p[j]) if v > 0}})
                _, opts = factors(view)
                dist = ranking(opts, self.coeff[str(branch)], 'mix')
                p[j] = [dist.get(str(i), 0.0) for i in r['bag']]
        joint = np.concatenate((kind[:, :1] * move, kind[:, 1:2] * swap, kind[:, 2:]), 1)
        joint = conditional(joint ** self.coeff['temp'][0])
        drugs = conditional(np.broadcast_to(self.items, (len(rows), len(self.items))))
        actions = np.concatenate((joint[:, :17], joint[:, 17:18] * drugs, joint[:, 18:]), 1)
        if not np.isfinite(actions).all() or not np.allclose(actions.sum(1), 1):
            raise ValueError('无法得到有效预测')
        return dict(actions=actions.astype(np.float32), replacement=refill.astype(np.float32), move_ids=mi, slot_ids=si, item_ids=np.broadcast_to(self.item_ids, drugs.shape))
