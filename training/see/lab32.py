"""检查用库的编译和驱动。build：用正式库同一条编译命令另编 lab32.so；play：随机走子跑一批局。"""
import ctypes as ct
import json
import subprocess as sp
import sys
from pathlib import Path
import numpy as np
import env

HERE=Path(__file__).resolve().parent
BUILD=HERE.parent/'build'

def build(src='lab32.cpp',out='lab32.so',folder=HERE,flags='-fno-access-control'):
    commands=sp.check_output(['ninja','-t','commands','arena'],cwd=BUILD,text=True).splitlines()
    compile_=next(x for x in commands if x.endswith('/see/arena.cpp'))
    link=next(x for x in commands if ' -o libarena.so ' in x)
    obj='CMakeFiles/arena.dir/arena.cpp.o'
    made=BUILD/(out+'.o')
    for x in (compile_,link):
        x=x.replace(obj,str(made)).replace(str(HERE/'arena.cpp'),f'{folder/src} -I{folder} {flags}').replace(' -o libarena.so ',f' -o {out} ')
        sp.run(x,cwd=BUILD,shell=True,check=True)
    made.unlink()

def preload(code,out):
    first=next(x for x in sp.check_output(['ninja','-t','commands','arena'],cwd=BUILD,text=True).splitlines() if x.endswith('/see/arena.cpp'))
    sp.run(first.split(' -DNDEBUG')[0].replace('-Darena_EXPORTS','')+f' -U_FORTIFY_SOURCE -fno-builtin -shared -fPIC -x c++ - -o {out}',cwd=BUILD,shell=True,check=True,input=code,text=True)

def zero():
    """检查时预先装进来：新内存一律清零，结构体逐字节比较才不会被没用到的尾巴干扰。"""
    preload('#include <cstdlib>\n#include <malloc.h>\n#include <cstring>\n#include <new>\nvoid* operator new(std::size_t n){void* p=std::malloc(n);if(!p)throw std::bad_alloc();return std::memset(p,0,malloc_usable_size(p));}','zero.so')

def arena(pool,n,threads=None,so='lab32.so'):
    """正式的 Arena，只把库换成检查用的那份。"""
    load=ct.CDLL
    try:
        ct.CDLL=lambda name,**kw:load(str(BUILD/so),**kw)
        e=env.Arena(pool,n,threads)
    finally: ct.CDLL=load
    if so=='lab32.so':
        e.lib.lab_dump.restype=ct.c_char_p
        for f in (e.lib.lab_collect,e.lib.lab_plan): f.argtypes=[ct.c_void_p]; f.restype=None
    return e

def choose(rng,mask,info,skill=.85):
    """多数时候出招，其余在合法动作里随便选；多数局面能打到替换、变形和阵亡。"""
    w=mask.astype(float)
    w[:,17]*=.02; w[:,11:17]*=.1
    has=mask[:,:5].any(1)
    w[:,:5]*=np.where(has,skill/np.maximum(mask[:,:5].sum(1),1)*10,1)[:,None]
    w[:,17]+=1e-9*(mask[:,17]>0)
    w/=w.sum(1,keepdims=True)
    return (rng.random((len(w),1))>w.cumsum(1)).sum(1).clip(0,17)

def play(pool,n,seed,threads=None,so='lab32.so',each=None,audit=False,plan=None,seeds=None):
    rng=np.random.default_rng(seed)
    if plan is None: plan,_=pool.deal(rng,n)
    if seeds is None: seeds=np.arange(seed,seed+n)
    e=arena(pool,n,threads,so)
    if so=='lab32.so': e.lib.lab_audit(int(audit))
    e.reset(plan,seeds)
    steps=0
    while (e.info[:,0]==0).any() and steps<600:
        if each: each(e)
        live=e.info[:,0]==0
        a=np.full(n,17)
        a[live]=choose(rng,e.mask[live],e.info[live])
        e.step(a); steps+=1
    return e

if __name__=='__main__': build()
