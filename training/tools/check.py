"""版本核对：引擎摘要、编号表、存档三者必须一致，存档里不能有坏数。用法：python tools/check.py 存档.pt ..."""
import json,sys,torch
from pathlib import Path
from version import engine_id
root=Path(__file__).resolve().parents[1]
now=engine_id();ok=json.loads((root/'see/ids.json').read_text())['engine']==now
print('引擎',now,'编号表一致',ok)
for f in sys.argv[1:]:
    a=torch.load(f,map_location='cpu',weights_only=True)
    same=a['engine_sha256']==now;bad=sum(int((~torch.isfinite(t)).sum()) for t in a['model'].values())
    print(f,'第',a['step'],'步',a['games'],'局','能续训' if 'optimizer' in a else '只能推理','版本一致',same,'坏数',bad)
    ok&=same and not bad
sys.exit(not ok)
