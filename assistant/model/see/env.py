"""以模型目录下的 engine 为工作目录，读取配置和插件。"""
import ctypes as ct
import json
import os
import sys
from pathlib import Path
import numpy as np
from draft import Rules

HERE=Path(__file__).resolve().parent
from schema21 import D,BOARD,MOVED,UNKNOWN_PET,moves,sources,tables
A=18

def probs(weights):
    w=np.array(list(weights),float)
    if (w<0).any() or not w.sum()>0:
        raise ValueError("配置权重非法")
    return w/w.sum()

class Pool:
    def __init__(self,cfg=None):
        config_dir=HERE
        self.cfg=json.loads((config_dir/"builds.json").read_text()) if cfg is None else cfg
        self.ids=np.array([p["id"] for p in self.cfg["pets"]])
        self.rules=Rules(self.ids)
        self.attributes=np.array([p["attributes"] for p in self.cfg["pets"]],np.float32)/150
        self.entries=[]
        self.choices=[]
        self.tiers=sorted(self.cfg["tiers"],key=lambda t:0 if t=="low" else int(t))
        for pet in self.cfg["pets"]:
            d=[]
            for v in pet["variants"]:
                d.append((len(self.entries),v["weight"]))
                for title in self.cfg["titles"]:
                    for tier in self.tiers:
                        cv=dict(v["cultivate"],titleId=title["id"],inscriptions=v["marks"][tier])
                        self.entries.append(dict(v,cultivate=cv))
            self.choices.append(d)
        self.move_ids=moves(self.entries)
        self.source_ids=sources()|{MOVED+m for m in self.move_ids}
        from schema21 import collected
        self.priority_ids=collected().get('priority_ids',{})
        self.known_pets={*self.ids.tolist(),UNKNOWN_PET,*self.priority_ids.get('pets',[])}
        self.pet_ids=np.array([x["petId"] for x in self.entries])
        self.items=sorted(map(int,self.cfg["medicines"]))

class Arena:
    def __init__(self,pool,n,threads=None):
        if threads is None:
            threads=int(os.environ.get("THREADS",8))
        self.n=n
        self.pool=pool
        self.base=np.empty((n,D),np.float32)
        cols=D+2*(len(pool.ids)+len(pool.rules.other))
        self.x=np.empty((n,cols),np.float32)
        self.mask=np.empty((n,A),np.uint8)
        self.info=np.zeros((n,20),np.int32)
        lib=self.lib=ct.CDLL(str(HERE.parent/"build/libarena.dll"))
        if lib.arena_width()!=D: raise RuntimeError("请重编 arena，列数不一致")
        lib.arena_error.restype=ct.c_char_p
        lib.arena_new.argtypes=[ct.c_char_p,ct.c_int,ct.c_int]
        lib.arena_new.restype=ct.c_void_p
        lib.arena_delete.argtypes=[ct.c_void_p]
        lib.arena_delete.restype=None
        lib.arena_run.argtypes=[ct.c_void_p]*7
        self._strided=hasattr(lib,'arena_run_strided')
        if self._strided:
            lib.arena_run_strided.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_void_p,ct.c_void_p,ct.c_void_p,ct.c_int,ct.c_void_p,ct.c_void_p]
        lib.arena_unknown.argtypes=[ct.c_void_p]
        lib.arena_unknown.restype=ct.c_char_p
        self.unknown={}
        self.ptr=lib.arena_new(json.dumps(dict(pool.cfg,entries=pool.entries,**tables(pool))).encode(),n,threads)
        if not self.ptr:
            raise RuntimeError(lib.arena_error().decode())

    def close(self):
        if self.ptr:
            self.lib.arena_delete(self.ptr)
            self.ptr=None
    def __enter__(self):
        return self
    def __exit__(self,*args):
        self.close()
