import numpy as np

def finalists(first, total, width):
    r, m, n = first.shape
    if not (m >= 2 and 2 <= n and (total > m * n) and (width > 0) and np.isfinite(first).all()):
        raise ValueError('首轮数据不足')
    mu = first.mean(2)
    best = mu.argmax(1)
    d = first[np.arange(r), best, None, :] - first
    se = d.std(2, ddof=1) / np.sqrt(n)
    possible = d.mean(2) <= width * se
    priority = mu + 2 * possible
    order = np.argsort(-priority, axis=1, kind='stable')
    remain = total - n * m
    k = np.where((possible.sum(1) >= 3) & (remain % 3 == 0), 3, 2)
    if (remain % k).any():
        raise ValueError('余量不能整粒平分')
    return (order[:, :3], k)
