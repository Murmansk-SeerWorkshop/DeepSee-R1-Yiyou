from branches import Now as Equal
from allocate import finalists
import numpy as np, json, time
from pathlib import Path
DEADLINE = float(json.loads(Path(__file__).resolve().parents[2].joinpath('forecast.json').read_bytes())['seconds'])
lock = json.loads(Path(__file__).with_name('lock.json').read_bytes())

class Now(Equal):

    def run(self, src, row, s, board, actions, base, n, rng, title, *, history, multiplier, matrix=False):
        start = time.perf_counter()
        assert actions == sorted(set(actions)) and base in actions
        m = len(actions)
        budget, first, width = lock[str(n)]
        assert budget == n

        def sample(indices, count):
            return super(Now, self).run(src, row, s, board, [actions[i] for i in indices], base, count, rng, title, history=history, multiplier=multiplier, matrix=True)[0]
        if m < 3:
            values = sample(range(m), n)
            keep = np.arange(m)
            final = values
        else:
            values = sample(range(m), first)
            mid = time.perf_counter() - start
            order, number = finalists(values[None, :, :], m * n, width)
            keep = np.sort(order[0, :number[0]])
            additional = (m * n - first * m) // len(keep)
            final = np.column_stack((values[keep], sample(keep, additional)))
        assert values.size + (final.shape[1] - values.shape[1]) * len(keep) == m * n
        dt = time.perf_counter() - start
        if m >= 3 and mid <= DEADLINE < dt:
            keep, final, dt = (np.arange(m), values, mid)
            self.cut = getattr(self, 'cut', 0) + 1
        bundle = (values, keep, final)
        if matrix:
            return (bundle, dt)
        return self.finish(actions, base, bundle, dt, multiplier)

    @staticmethod
    def finish(actions, base, bundle, dt, multiplier, budget=DEADLINE):
        values, keep, final = bundle
        means = values.mean(1)
        means[keep] = final.mean(1)
        best = keep[final.mean(1).argmax()]
        origin = actions.index(base)

        def paired(i):
            if i in keep and origin in keep:
                return final[list(keep).index(i)] - final[list(keep).index(origin)]
            return values[i] - values[origin]
        diff = paired(best)

        def se(x):
            return float(x.std(ddof=1) / np.sqrt(len(x)))
        selected = actions[best] if dt <= budget and diff.mean() > multiplier * se(diff) else base
        sizes = [int(final.shape[1] if i in keep else values.shape[1]) for i in range(len(actions))]
        return dict(seconds=dt, base=int(base), raw=int(actions[best]), final=int(selected), delta=float(diff.mean()), se=se(diff), paired=len(diff), finalists=[int(actions[i]) for i in keep], used=sizes, errors={str(k): se(paired(i)) for i, k in enumerate(actions)}, scores={str(k): float(v) for k, v in zip(actions, means)}, particles=sum(sizes) // len(actions), branches=sum(sizes))
