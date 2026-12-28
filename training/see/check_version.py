"""用旧引擎存档和当前源码验证恢复闸。只读，不改存档。"""
from pathlib import Path
import sys
from learn import load
from version import engine_id
import torch

file=Path(sys.argv[1])
saved=torch.load(file,map_location="cpu",weights_only=True)
print("存档",saved.get("engine_sha256"),"当前",engine_id(),flush=True)
try:
    load(file)
except ValueError as e:
    assert "引擎源码摘要不匹配" in str(e)
    print(e)
else:
    raise AssertionError("旧版本被接受")
