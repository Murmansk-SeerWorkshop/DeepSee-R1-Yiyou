"""主线程互斥墙钟计时。采样的 Kineto CPU、CUDA 事件单列，不能与墙钟或并行模拟时间相加。"""
from collections import Counter
from contextlib import contextmanager,nullcontext
from time import perf_counter
import json,torch
active=False
trace=None
cost=Counter()
hits=Counter()
def span(name):
    return timed(name) if active else nullcontext()
@contextmanager
def timed(name):
    with (torch.profiler.record_function('arena/'+name) if trace else nullcontext()):
        start=perf_counter()
        try:
            yield
        finally:
            cost[name]+=perf_counter()-start
            hits[name]+=1
def sample(i):
    global trace
    if not active: return
    if i==16:
        activities=[torch.profiler.ProfilerActivity.CPU]
        if torch.cuda.is_available():
            activities.append(torch.profiler.ProfilerActivity.CUDA)
        trace=torch.profiler.profile(activities=activities)
        trace.start()
    if i==28 or (i<0 and trace):
        trace.stop()
        groups={e.key:[e.count,e.cpu_time_total/1e6,e.device_time_total/1e6] for e in trace.key_averages()
                if e.key.startswith('arena/') or e.key in ('aten::to','aten::_to_copy','aten::empty','aten::copy_',
                'cudaStreamSynchronize','cudaMemcpyAsync','cudaDeviceSynchronize','cudaLaunchKernel')}
        print('PROFILE samples/count/cpu_sec/device_sec',json.dumps(groups),flush=True)
        trace=None
def report(seconds):
    if not active: return
    print('PROFILE elapsed',seconds,'seconds',json.dumps(dict(cost)),'calls',json.dumps(dict(hits)),
          'fraction',json.dumps({k:v/seconds for k,v in cost.items()}),flush=True)
    cost.clear()
    hits.clear()
