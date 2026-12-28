"""Single-node synchronous PPO. Collectives stay outside the compiled forward."""
import hashlib
import os
from datetime import timedelta

import numpy as np
import torch
import torch.distributed as dist

import branches
import forecast233
from device import CPU, DEVICE, mark, mixed
import rollout

world = int(os.environ['WORLD_SIZE'])
rank = int(os.environ['RANK'])
leader = rank == 0


def start(args):
    if args.async_pipeline:
        raise ValueError('多卡禁用 --async-pipeline，请去掉该参数')
    if world != int(os.environ['LOCAL_WORLD_SIZE']):
        raise ValueError('只支持单机 torchrun')
    cores = sorted(os.sched_getaffinity(0))
    local = int(os.environ['LOCAL_RANK'])
    own = cores[local::world] or [cores[local % len(cores)]]
    os.sched_setaffinity(0, own)
    args.threads = min(len(own), args.threads or max(1, len(cores)//world))
    os.environ['OMP_NUM_THREADS'] = os.environ['THREADS'] = str(args.threads)
    os.environ.setdefault('TORCHINDUCTOR_COMPILE_THREADS', str(min(4, args.threads)))
    if not leader:
        os.environ.pop('SEER_BP_REPORT', None)
    if not CPU:
        torch.cuda.set_device(0)  # learn.py restricts visibility before importing torch
    dist.init_process_group('gloo' if CPU else 'nccl',
                            timeout=timedelta(seconds=int(os.getenv('SEER_DIST_TIMEOUT', '600'))))


def broadcast(value):
    data = [value]
    dist.broadcast_object_list(data, src=0)
    return data[0]


def gather(value):
    values = [None]*world
    dist.all_gather_object(values, value)
    return values


def stream(rng):
    return dict(numpy=rng.bit_generator.state, cpu=torch.get_rng_state().numpy().tobytes().hex(),
                cuda=None if CPU else torch.cuda.get_rng_state().numpy().tobytes().hex())


def initialize(net, opt, rng, state, seed, previous):
    # Initialize every trainable component before splitting the sampling streams.
    with torch.no_grad():
        for p in parameters(net, opt):
            dist.broadcast(p, 0)
    saved = previous and previous['step'] == state['step'] and previous['streams']
    if rank and saved and rank < len(saved):
        item = saved[rank]
        rng.bit_generator.state = item['numpy']
        torch.set_rng_state(torch.tensor(list(bytes.fromhex(item['cpu'])), dtype=torch.uint8))
        if not CPU and item['cuda'] is not None:
            torch.cuda.set_rng_state(torch.tensor(list(bytes.fromhex(item['cuda'])), dtype=torch.uint8))
        elif not CPU:
            torch.cuda.manual_seed(torch.initial_seed())
    elif rank:
        child = np.random.SeedSequence([seed, state['step'], rank])
        rng.bit_generator.state = np.random.default_rng(child).bit_generator.state
        torch.manual_seed(int(child.generate_state(1, dtype=np.uint64)[0]))
    opt.parallel_rng = dict(step=state['step'], streams=gather(stream(rng)))


def parameters(net, opt):
    params = list(net.parameters())
    if hasattr(opt, 'forecaster'):
        params += list(opt.forecaster[0].parameters())
    return params


def normalize(adv):
    a = adv.double()
    moments = torch.stack((a.sum(), a.square().sum(), a.new_tensor(a.numel())))
    dist.all_reduce(moments)
    total, squares, n = moments
    mean = total / n.clamp_min(1)
    var = (squares-total*mean).clamp_min(0)/(n-1).clamp_min(1)
    return (adv-mean.to(adv.dtype))/(var.sqrt().to(adv.dtype)+1e-6)


def aligned(game, width, grouped):
    batches = list(branches.batches(game, width, grouped)) if len(game) else []
    # Ranks with no rows still join reductions. No repeated games or padded targets.
    size = torch.tensor(len(batches), device=DEVICE)
    dist.all_reduce(size, op=dist.ReduceOp.MAX)
    batches.extend([game.new_empty(0, dtype=torch.long)]*(int(size)-len(batches)))
    return batches


def means(terms):
    # Exact global denominators for policy, sparse value, entropy, KL and both labels.
    sums = torch.stack([t for t, n in terms])
    counts = torch.stack([sums.new_tensor(n) if isinstance(n, int) else n.float() for t, n in terms])
    stats = torch.stack((sums.detach(), counts))
    dist.all_reduce(stats)
    total, count = stats
    if not torch.isfinite(total).all():
        raise FloatingPointError('non-finite distributed loss')
    # Display the global mean, differentiate only this rank's share before averaging.
    return (total + world*(sums-sums.detach()))/count.clamp_min(1), count


def average(params):
    # A globally unused parameter must stay None so Adam does not advance its moments.
    used = torch.tensor([p.grad is not None for p in params], device=DEVICE, dtype=torch.int32)
    dist.all_reduce(used, op=dist.ReduceOp.MAX)
    active = [p for p, flag in zip(params, used.tolist()) if flag]
    flat = torch.cat([(p.grad if p.grad is not None else torch.zeros_like(p)).reshape(-1)
                      for p in active])
    dist.all_reduce(flat)
    flat.div_(world)
    for p, g in zip(active, flat.split([p.numel() for p in active])):
        p.grad = g.view_as(p)


def update(net, base, opt, scaler, data, hp, beta, losses, times):
    x, m, a, old, v, z = data
    adv = normalize(hp.get('advantages', z-v))
    bp = hp.get('bp', False)
    forecast = not bp and 'forecaster' in hp
    params = parameters(base, opt) if forecast else list(base.parameters())
    mb = hp['minibatch']
    start = mark()
    for _ in range(hp['epochs']):
        for k in aligned(hp.get('membership', a), mb, hp.get('method') in ('D', 'E')):
            while True:
                opt.zero_grad(set_to_none=True)
                if forecast:
                    head, share = forecast233.prepare(hp)
                n = len(k)
                if n:
                    if hp.get('mark_cudagraph'):
                        torch.compiler.cudagraph_mark_step_begin()
                    with mixed(rollout.AMP):
                        model = net if n == mb else base
                        out = model(x[k], m[k], bp, forecast=forecast)
                    lp, val = out[:2]
                    chosen = lp.gather(1, a[k,None]).flatten()
                    log_ratio = chosen-old[k]
                    ratio = log_ratio.exp()
                    clipped = ratio.clamp(1-hp['clip'], 1+hp['clip'])
                    policy = -chosen if hp.get('imitation') else -torch.minimum(ratio*adv[k], clipped*adv[k])
                    err = (val-z[k]).square()
                    value = (err.sum(), n)
                    if hp.get('method') in ('B','C','E'):
                        enabled = hp['value_rows'][k]
                        value = ((err*enabled).sum(), enabled.sum())
                    terms = [(policy.sum(), n), value, (-(lp.exp()*lp).sum(), n),
                             ((ratio.detach()-1-log_ratio.detach()).sum(), n)]
                    if forecast:
                        terms.extend(forecast233.terms(head(out[2], share), hp['forecast_labels'][k], hp))
                else:
                    terms = [(z.new_zeros((), requires_grad=True), 0)]*(6 if forecast else 4)
                    if forecast:
                        hp['forecast_rejected'].append(a.new_zeros(()))
                values, counts = means(terms)
                policy, value, entropy, kl = values[:4]
                loss = policy if hp.get('imitation') else policy+hp['value']*value-beta*entropy
                if forecast:
                    aux = .03*(values[4]+values[5])
                    hp['forecast_losses'].append(aux.detach())
                    loss = loss+aux
                scaler.scale(loss).backward()
                average(params)
                if scaler.is_enabled():
                    scaler.unscale_(opt)
                groups = [g['params'] for g in opt.param_groups] if hp.get('method')=='F' else [list(base.parameters())]
                norms = [torch.nn.utils.clip_grad_norm_(g,hp['gradNorm']) for g in groups]
                norm = torch.stack(norms).norm()
                if torch.isfinite(norm):
                    break
                before = scaler.get_scale()
                if not scaler.is_enabled() or before <= 1:
                    raise FloatingPointError('non-finite averaged gradients')
                scaler.update()
                if not 0 < scaler.get_scale() < before:
                    raise FloatingPointError('non-finite norm without scaler overflow')
            if forecast:
                forecast233.step_head(hp, strict=True)
            scaler.step(opt)
            scaler.update()
            losses.append(torch.stack((policy.detach(), value.detach(), norm, (~torch.isfinite(norm)).float())))
            hp['kl_rows'].append(torch.stack((kl.detach()*counts[0], counts[0])))
            if hp.get('value_curve') is not None:
                hp['value_curve'].append((hp['wave'], bp, int(counts[0]), value.detach()))
            if bp:
                hp['bp_rows'].append((int(counts[0]), torch.stack((entropy.detach(),loss.detach(),
                    policy.detach(),value.detach(),(~torch.isfinite(norm)).float()))))
            yield
    times.append((start,mark()))


def verify(net, opt, step, streams):
    h = hashlib.sha256()
    for p in parameters(net, opt):
        if not torch.isfinite(p).all():
            raise FloatingPointError('non-finite parameters')
        h.update(p.detach().contiguous().cpu().numpy().tobytes())
    hashes = gather(h.hexdigest())
    if len(set(hashes)) != 1:
        raise RuntimeError(f'参数不一致 step={step} {hashes}')
    for key in ('numpy', 'cpu') if CPU else ('numpy','cpu','cuda'):
        if len({str(r[key]) for r in streams}) != world:
            raise RuntimeError(f'随机流重复 {key}')
    cores = gather(sorted(os.sched_getaffinity(0)))
    if leader:
        print('SYNC_OK',step,hashes,'cpus',cores,flush=True)


def report(net, opt, step, rng, hp, stats, unknown, health, summaries, samples, seconds,
           carry, picks, official, official_games, mix, past):
    rejected = int(torch.stack(hp['forecast_rejected']).sum()) if 'forecaster' in hp else None
    all_rows = gather(dict(stream=stream(rng), stats=stats, unknown=unknown, health=health,
                           summaries=summaries, samples=samples, seconds=seconds, carry=carry,
                           picks=picks, official=official, official_games=official_games,
                           mix=mix, rejected=rejected, history=past))
    streams = [r['stream'] for r in all_rows]
    opt.parallel_rng = dict(step=step, streams=streams)
    if os.getenv('SEER_SYNC_CHECK') == '1':
        verify(net, opt, step, streams)
    def total(key):
        return sum(r[key] for r in all_rows)
    def flatten(key):
        return [v for r in all_rows for v in r[key]]
    ids = {}
    for r in all_rows:
        for key,(count,where) in r['unknown']['ids'].items():
            ids.setdefault(key,[0,where])[0] += count
    unknown = dict(count=sum(v[0] for v in ids.values()), ids=ids)
    valid = [r for r in all_rows if r['health'] is not None]
    health, summaries = valid[0]['health'], valid[0]['summaries']
    mse = {}
    for group, keys, weight in (('samples', ('all','zero'), lambda v:v['samples']),
                                ('bp_rows', ('bp',), lambda v:v['bp_rows']),
                                ('battle_rows', ('battle','simple','battle_zero'), lambda v:v['samples']-v['bp_rows'])):
        n = sum(weight(r['health']) for r in valid)
        if group != 'battle_rows' or summaries:
            mse[group] = n
        for key in keys:
            if key in health or key in summaries:
                mse[key] = sum((r['health'] | r['summaries'])[key]*weight(r['health'])
                               for r in valid if weight(r['health']))/n if n else None
    kl, rows = torch.stack(hp['kl_rows']).sum(0).tolist()
    extra = dict(world_size=world, approx_kl=kl/rows, histories=[r['history'] for r in all_rows],
                 batch_per_rank=hp['batch'], global_minibatch_target=world*hp['minibatch'])
    if rejected is not None:
        extra['forecast_masked_targets'] = total('rejected')
    batches = flatten('stats')
    for batch in batches:
        if not batch['samples']:
            # Zero contribution to weighted entropy; no NaN in JSON.
            batch['entropy'] = 0.
    return (batches, unknown, mse, extra, flatten('samples'), max(r['seconds'] for r in all_rows),
            total('carry'), total('picks'), total('official'), total('official_games'), total('mix'))
