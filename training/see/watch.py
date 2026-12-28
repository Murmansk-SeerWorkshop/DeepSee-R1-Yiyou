"""每半小时以真实评测回放一版末档，按窗口汇总训练侧行为。"""
import json,os,time
from pathlib import Path
from collections import Counter
import torch
from env import HERE

def atomic(path,data):
    tmp=path.with_suffix('.tmp')
    tmp.write_text(json.dumps(data,ensure_ascii=False,allow_nan=False)+'\n')
    os.replace(tmp,path)

def status(run,state,seconds,stats,samples,unknown):
    path=run/'current.json'
    mem=Path('/sys/fs/cgroup/memory.current')
    row=dict(utc=time.time(),pid=os.getpid(),parent=os.getppid(),cgroup=Path('/proc/self/cgroup').read_text().strip(),
             nice=os.getpriority(os.PRIO_PROCESS,0),threads=os.environ.get('OMP_NUM_THREADS'),
             loadavg=os.getloadavg(),step=state['step'],games=state['games'],seconds=seconds,
             engine=state['engine_sha256'],batch_gps=sum(b['games'] for b in stats)/seconds,
             batch_dps=sum(b['decisions'] for b in stats)/seconds,
             gpu_busy=sum(samples)/len(samples) if samples else None,unknown=unknown,
             peak_mib=torch.cuda.max_memory_allocated()/2**20 if torch.cuda.is_available() else None)
    atomic(path,row)
    if os.environ.get('RETURN'):
        atomic(Path(os.environ['RETURN'])/(run.name+'-current.json'),row)

def evaluate_window(run,checkpoint,state):
    from evaluate import match
    target=run/'behavior'
    target.mkdir(exist_ok=True)
    previous=target/'latest.json'
    last=json.loads(previous.read_text())['step'] if previous.exists() else 0
    # 从重启前最后一次已存档的编号接上，同步去重中断时落在存档之后的日志行。
    rows={}
    with (run/'train.jsonl').open() as f:
        for line in f:
            try:
                r=json.loads(line)
            except json.JSONDecodeError:
                continue
            if last<r['step']<=state['step']:
                rows[r['step']]=r
    from itertools import groupby
    for joint,items in groupby(sorted(rows.values(),key=lambda r:r['step']),key=lambda r:r.get('joint',False)):
        window=list(items)
        endpoint=window[-1]
        file=run/f"step-{endpoint['step']:08d}.pt"
        emit_window(run,file,endpoint,window,target,previous,joint)

def emit_window(run,checkpoint,state,window,target,previous,joint):
    from evaluate import match
    from lineups import survey
    from options_audit import describe
    folder=target/(checkpoint.stem+'-'+str(time.time_ns()))
    folder.mkdir()
    with torch.random.fork_rng():
        from thermal.dual import evaluate
        temps=evaluate(checkpoint,folder,HERE.parent/'step-00001409.pt')
        from thermal.duel import previous as prior_match
        prior=prior_match(checkpoint,folder,HERE.parent/'step-00001409.pt')
        board=survey(checkpoint)
    ev=json.loads(next(folder.glob('*.json')).read_text())['all']
    total=Counter()
    n=samples=0
    for r in window:
        for b in r['batches']:
            total.update(b['behaviors'])
            n+=b['player_games']
            samples+=b['samples']
    def rate(k):
        return total[k]/total['controlled'] if total['controlled'] else None
    record=dict(utc=time.time(),step=state['step'],games=state['games'],checkpoint=checkpoint.name,
        engine=state['engine_sha256'],elapsed=state['elapsed'],player_games=n,
        entropy=sum(b['entropy']*b['samples'] for r in window for b in r['batches'])/samples,
        swap_per_game=total['swap']/n,swap_per_turn=total['swap']/total['regular'],
        after_death=total['death']/n,drug_per_game=(total['drug_ctrl']+total['drug_free'])/n,
        controlled_drug=rate('drug_ctrl'),controlled_swap=rate('ctrl_swap'),
        escape=total['escape']/total['threatened'] if total['threatened'] else None,
        cap=sum(b['cap'] for r in window for b in r['batches'])/sum(b['games'] for r in window for b in r['batches']),
        counts=total,options=describe(total),opponent='v1-1409',wdl=ev['wdl'],win_rate=ev['win_rate'],seats=ev['seats'],
        eval_cap=ev['cap'],eval_control=ev['control'],eval_switch_per_game=ev['per_game']['swap'])
    bp_rows=sum(r.get('bp',{}).get('samples',0) for r in window)
    def bp_avg(k):
        return sum(r['bp'][k]*r['bp']['samples'] for r in window if r.get('bp',{}).get('samples'))/bp_rows if bp_rows else None
    record.update(temperatures=temps,prior=prior,joint=joint,phase='开启 BP 后' if joint else '开启 BP 前',
        bp_samples=bp_rows,bp_entropy=bp_avg('entropy'),bp_loss=bp_avg('loss'),
        coefficient=state['coefficient'],board=board,first_step=window[0]['step'],
        eval_discard=sum(b['discard'] for b in json.loads(next(folder.glob('*.json')).read_text())['stats']))
    atomic(folder/'behavior.json',record)
    atomic(previous,record)
    if os.environ.get('RETURN'):
        out=Path(os.environ['RETURN'])
        atomic(out/('behavior-'+checkpoint.stem+'.json'),record)
        import shutil
        for report in folder.glob('*-vs-v1.*'):
            shutil.copyfile(report,out/report.name)
        for report in (folder/'t025').glob('*-vs-v1.*'):
            shutil.copyfile(report,out/('t025-'+report.name))
        for report in (folder/'prior').glob('*-vs-step-*.*'):
            shutil.copyfile(report,out/('prior-'+report.name))
    print('BEHAVIOR',json.dumps({k:v for k,v in record.items() if k!='board'},ensure_ascii=False),flush=True)
    from progress import render
    render(target)
