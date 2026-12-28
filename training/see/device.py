"""SEER_CPU=1 时用 CPU 跑通检查，平时用 CUDA。"""
import os,time
from contextlib import nullcontext
import torch
CPU=os.environ.get('SEER_CPU')=='1'
DEVICE='cpu' if CPU else 'cuda'

tier='mixed'
def mixed(dtype):
    return nullcontext() if CPU or tier=='full' or dtype==torch.float32 else torch.autocast('cuda',dtype=dtype)

def mark():
    if CPU:
        return time.perf_counter()
    event=torch.cuda.Event(enable_timing=True)
    event.record()
    return event

def elapsed(intervals):
    if CPU:
        return sum(b-a for a,b in intervals)
    return sum(a.elapsed_time(b) for a,b in intervals)/1000
