#!/usr/bin/env python3
"""Run from the built package root. Only the temporary test run is written."""
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def require(ok, what):
    if not ok:
        raise RuntimeError(what)


def check():
    start = time.monotonic()
    cpu = os.getenv('SEER_CPU') == '1'
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    require(n >= 2, '至少指定两进程')
    root = Path.cwd()
    for name in ['see/parallel_ppo.py', 'build/libarena.so', 'play', 'engine', 'configs/medium.json']:
        require((root/name).exists(), f'缺 {name}，请在编译好的包根目录运行')
    env = dict(os.environ, SEER_ENGINE=str(root/'engine'), SEER_SYNC_CHECK='1',
               SEER_FORECAST='1', SEER_DIST_TIMEOUT='120', PYTHONPATH=str(root/'see'),
               LD_LIBRARY_PATH=str(root/'build/sim')+':'+os.getenv('LD_LIBRARY_PATH',''),
               MKL_NUM_THREADS='1', OPENBLAS_NUM_THREADS='1', PYTHONDONTWRITEBYTECODE='1')
    print('启动',n,'进程', 'CPU/Gloo' if cpu else 'CUDA/NCCL',flush=True)
    with tempfile.TemporaryDirectory(dir=root, prefix='.sync-check-') as folder:
        run = Path(folder)
        (run/'settings.json').write_bytes((root/'configs/medium.json').read_bytes())
        cmd = [sys.executable,'-m','torch.distributed.run','--standalone',f'--nproc-per-node={n}',
               '--max-restarts=0','--',str(root/'see/learn.py'),'--run',folder,'--bp','--continuous',
               '--size','debug','--epochs','1','--waves','1','--lanes','1','--infer-batch','3',
               '--minibatch','64','--compile-mode','none','--split-forward','--no-probe','--tf32',
               '--precision','bfloat16','--behavior-seconds','0','--save-seconds','0','--rate','0']
        for step in (1,2):
            args = cmd+['--until',str(step)]
            if step==2:
                args += ['--resume',str(run/'step-00000001.pt')]
            log = run/f'launch-{step}.log'
            with log.open('w') as f:
                proc = subprocess.Popen(args,cwd=root/'play',env=env,stdout=f,stderr=subprocess.STDOUT)
                try:
                    proc.wait(timeout=max(0,270-(time.monotonic()-start)))
                except BaseException:
                    proc.terminate()
                    proc.wait(timeout=30)
                    raise
            lines = log.read_text().splitlines()
            if proc.returncode:
                print('\n'.join(lines[-100:]),file=sys.stderr)
                raise RuntimeError(f'第 {step} 步训练退出码 {proc.returncode}')
            ok = [l for l in lines if l.startswith(f'SYNC_OK {step} ')]
            require(len(ok)==1,f'第 {step} 步缺少唯一的全卡参数与随机流检查结果')
            require((run/f'step-{step:08d}.pt').stat().st_size>0,'存档为空')
            rows = list(map(json.loads,(run/'train.jsonl').read_text().splitlines()))
            require([r['step'] for r in rows]==list(range(1,step+1)), '日志重复或缺步')
            row = rows[-1]
            require(row['world_size']==n and row['games']==3*n*step,'进程数或局数错误')
            require(len(row['batches'])==n and row['decisions']>0,'采样或决策数错误')
            require(row['discard']==row['skipped']==row['unknown']['count']==0,'弃局、跳步或未知编号')
            require(all(map(math.isfinite,[*row['loss'],row['forecast_loss'],row['approx_kl']])), '损失非有限')
            print(ok[0],flush=True)
            print('第',step,'步，累计',row['games'],'局',row['decisions'],'次决策，KL',row['approx_kl'])
    print('通过：同步训练、全卡参数一致、随机流不同、存档续训和计数，耗时 %.1f 秒'%(time.monotonic()-start))


if __name__=='__main__':
    try:
        check()
    except Exception as e:
        print('自检未通过：',e,file=sys.stderr)
        sys.exit(1)
