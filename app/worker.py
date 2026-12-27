"""DeepSee R1-伊优 本地建议引擎启动器。"""
import ctypes
import json
import os
from pathlib import Path
import select
import hashlib
import signal
import subprocess
import sys

base = Path(__file__).resolve().parents[1]

def active_release():
    name=(base/'active').read_text(encoding='utf-8-sig').strip()
    if not name or Path(name).name!=name or name in ('.','..'):
        raise RuntimeError('active 不是发布目录名')
    root=base/name
    meta=json.loads((root/'g4-45.json').read_text())
    model=root/meta['file']
    if model.parent!=root or not model.is_file() or not Path(str(model)+'.json').is_file():
        raise RuntimeError('当前发布缺少存档')
    if type(meta.get('step')) is not int or not name.startswith(f"step-{meta['step']:08d}-"):
        raise RuntimeError('模型步数与发布目录不符')
    for k in ('build/libarena.so','build/plugins/moves_lib/liblib_1.so','build/plugins/soul_lib/liblib_1.so',
              'see/version.py','see/builds.json','play/scripts/data/processed/seer_unity.sqlite','engine'):
        if not (root/k).exists():
            raise RuntimeError('当前发布不完整')
    if (root/'play/resources').resolve()!=(root/'build/plugins').resolve():
        raise RuntimeError('插件指向其他发布')
    return root

def digest(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()[:8]

def main():
    try:
        root=active_release()
    except (OSError,ValueError,KeyError,TypeError,RuntimeError) as error:
        print(json.dumps(dict(type='release_error', status='active 指向的发布不完整，请核对版本'),ensure_ascii=False),flush=True)
        print(error,file=sys.stderr)
        return 1
    # Only immutable third-party dependencies use the WSL cache. Always read the selected
    # release's see/, library and current scripts directly. Never copy over a mapped .so.
    fast=Path.home()/'seer-ai-cache'/'lib'
    lib=fast if (fast/'.done').is_file() else base/'lib'
    temp=base/'temp'
    temp.mkdir(exist_ok=True)
    script=base/'engine/advise.py'
    files=f"脚本 {digest(script)} 库 {digest(root/'build/libarena.so')}"
    os.environ.update(SEER_ENGINE=str(root/'engine'),PYTHONPATH=f"{root}/see:{lib}",
                      SEER_CPU='1',PYTHONDONTWRITEBYTECODE='1',THREADS='1',
                      OMP_NUM_THREADS='2',OPENBLAS_NUM_THREADS='1',MKL_NUM_THREADS='2',
                      TMPDIR=str(temp),TORCH_HOME=str(temp),PYTHONPYCACHEPREFIX=str(temp/f'no-pyc-{os.getpid()}'))
    logs=base/'app/exercise/logs' if sys.argv[1:]==['--exercise'] else base/'logs'
    cmd=[sys.executable,'-Bu',str(script),'--progress','--logs',str(logs)]
    # 子进程直读标准输入。父进程只等管道挂断，载入中关窗也能收掉本轮进程。
    pipe = select.poll()
    pipe.register(0, select.POLLHUP|select.POLLERR)
    parent = os.getpid()
    def guard():
        if ctypes.CDLL(None).prctl(1,signal.SIGKILL,0,0,0) or os.getppid()!=parent:
            os._exit(1)
    print(json.dumps({'type':'loading','release':root.name,'files':files}),flush=True)
    with subprocess.Popen(cmd,cwd=root/'play',preexec_fn=guard) as child:
        try:
            while child.poll() is None:
                if pipe.poll(150):
                    try:
                        child.wait(timeout=1.2)
                    except subprocess.TimeoutExpired:
                        child.terminate()
                    break
        finally:
            try:
                child.wait(timeout=1)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()
        return child.returncode

if __name__=='__main__':
    sys.exit(main())
