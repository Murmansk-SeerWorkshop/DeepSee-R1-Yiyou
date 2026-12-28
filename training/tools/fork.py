"""从一个完整档分出一支新的训练：权重和优化器不变，随机数换掉。
同一个档直接续十份，十份会打同样的局；先用本工具各换一个种子。
用法：python tools/fork.py 完整档.pt 新目录 种子"""
import os,sys,numpy as np,torch
from pathlib import Path
src,run,seed=Path(sys.argv[1]),Path(sys.argv[2]),int(sys.argv[3])
a=torch.load(src,map_location='cpu',weights_only=True)
a['rng']=np.random.default_rng(seed).bit_generator.state
a['torch_rng']=torch.Generator().manual_seed(seed).get_state()
if torch.cuda.is_available():a['cuda_rng']=torch.Generator('cuda').manual_seed(seed).get_state()
elif os.environ.get('SEER_CPU')!='1':sys.exit('看不到显卡，没法换显卡的随机数')
run.mkdir(parents=True,exist_ok=True)
if list(run.glob('step-*.pt')):sys.exit(f'{run} 里已有存档')
torch.save(a,run/src.name);print(run/src.name,'种子',seed)
