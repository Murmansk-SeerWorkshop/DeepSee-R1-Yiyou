"""把完整存档瘦成只能推理、当历史对手用的小档。用法：python tools/slim.py 完整档.pt 小档.pt"""
import sys,torch
a=torch.load(sys.argv[1],map_location='cpu',weights_only=True)
torch.save({k:a[k] for k in ('model','vocab','shape','engine_sha256','step','games')},sys.argv[2])
print(a['step'],a['games'],sum(t.numel() for t in a['model'].values()))
