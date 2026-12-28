"""终局回报与评测不变。记录持续训练最近五批，调整训练时显式记录起点与参数。"""
import json,os,time
from collections import deque
from pathlib import Path
from watch import atomic

def options(args):
    path=args.run/'settings.json'
    if not args.continuous or not path.exists():
        return {}
    cfg=json.loads(path.read_text())
    for key in ('bp','infer_batch','minibatch','scale_lr'):
        if key in cfg:
            setattr(args,key,cfg[key])
    print('LIVE',json.dumps(cfg,ensure_ascii=False),flush=True)
    return cfg

def recent(run,step):
    log=run/'train.jsonl'
    rows={}
    if log.exists():
        with log.open() as f:
            for line in f:
                try:
                    row=json.loads(line)
                except json.JSONDecodeError:
                    continue
                if step-10<row['step']<=step: rows[row['step']]=row
    return deque((rows[k] for k in sorted(rows)),maxlen=10)

def observe(run,rows,row):
    rows.append(row)
    if len(rows)<5: return
    def window(chunk):
        b=[u for r in chunk for u in r['batches']]
        total=lambda key:sum(u['behaviors'][key] for u in b)
        control=total('controlled')
        return dict(entropy=sum(u['entropy']*u['samples'] for u in b)/sum(u['samples'] for u in b),
                    swap=sum(u['behaviors']['swap'] for u in b)/sum(u['player_games'] for u in b),
                    controlled_drug=total('drug_ctrl')/control if control else None,
                    cap=sum(u['cap'] for u in b)/sum(u['games'] for u in b))
    tail=list(rows)
    current=window(tail[-5:])
    past=window(tail[:5]) if len(tail)==10 else None
    alarms=[]
    if row['games']<=380000 and current['entropy']<1.: alarms.append('early_entropy')
    if past and current['entropy']<.6*past['entropy']: alarms.append('rapid_drop')
    if current['swap']<1: alarms.append('swap')
    doc=dict(utc=time.time(),step=row['step'],games=row['games'],engine=row['engine_sha256'],
             elapsed=row['elapsed'],coefficient=row['coefficient'],current=current,past=past,alarms=alarms)
    atomic(run/'recent.json',doc)
    if os.environ.get('RETURN'):
        atomic(Path(os.environ['RETURN'])/'recent.json',doc)

def coefficient(schedule,state,tail):
    games=state['games']
    if schedule.get('anchor')=='last_batch':
        if 'entropy_anchor' not in state:
            start=tail[-1]['coefficient'] if tail else schedule.get('start',.036)
            state['entropy_anchor']=[games,start]
        base,start=state['entropy_anchor']
        progress=min(1.,max(0.,(games-base)/max(1,schedule['games']-base)))
        value=start+(schedule['end']-start)*progress
        return max(schedule['floor'],value) if games<schedule['floor_games'] else value
    base=schedule.get('from_games',0)
    progress=min(1.,max(0.,(games-base)/max(1,schedule['games']-base)))
    return schedule['start']+(schedule['end']-schedule['start'])*progress

def bp_stats(items):
    if not items: return dict(samples=0)
    counts,parts=zip(*items)
    total=sum(counts)
    import torch
    mean=sum(a*b for a,b in items)/total
    return dict(samples=total,updates=len(items),**dict(zip(('entropy','loss','policy','value','nonfinite'),mean.tolist())))

def import_pool(old,run,initial,actor,source,digest):
    """把早期历史档按本次显式迁移的词表补行，只作为对手，永不参与优化器恢复。"""
    import torch
    folder=run/'history'
    folder.mkdir(exist_ok=True)
    # 两次换版后也要保留最早的对手。同一步在交接点只取一份。
    paths={f.name:f for f in (Path(old)/'history').glob('step-*.pt')}
    paths.update({f.name:f for f in Path(old).glob('step-*.pt')})
    files=[paths[k] for k in sorted(paths)]
    if files:
        chosen=files[::max(1,len(files)//12)]
        if chosen[-1]!=files[-1]: chosen.append(files[-1])
        for path in chosen:
            obj=torch.load(path,map_location='cpu',weights_only=True)
            if obj['engine_sha256']!=source:
                raise ValueError(f"历史源与本次迁移的引擎不一致 {path}")
            actor.load_state_dict(initial.state_dict())
            actor.expand(obj['model'])
            dst=folder/path.name
            tmp=dst.with_suffix('.tmp')
            torch.save(dict(model=actor.state_dict(),vocab=actor.vocab,engine_sha256=digest,
                source_engine=source,step=obj['step'],games=obj['games']),tmp)
            os.replace(tmp,dst)
        print('history import',len(chosen),chosen[0],chosen[-1],flush=True)
