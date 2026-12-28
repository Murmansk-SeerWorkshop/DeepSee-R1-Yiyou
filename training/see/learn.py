"""同一轮两波采样共用冻结策略。第二波开始后才更新第一波，轮末无未消费样本。"""
import argparse,copy,json,os,subprocess,time,threading
parallel=None
if __name__=='__main__' and int(os.getenv('WORLD_SIZE','1'))>1:
    # Isolate CUDA before torch (including worker threads and fork_rng contexts).
    if os.getenv('SEER_CPU')!='1':
        local=int(os.environ['LOCAL_RANK'])
        visible=os.getenv('CUDA_VISIBLE_DEVICES')
        gpu=visible.split(',')[local].strip() if visible is not None else str(local)
        os.environ['CUDA_VISIBLE_DEVICES']=gpu
    import parallel_ppo as parallel
    if not parallel.leader:
        import sys
        sys.stdout=open(os.devnull,'w')
from pathlib import Path
from contextlib import ExitStack
from concurrent.futures import ThreadPoolExecutor
import numpy as np
import torch
from device import CPU,DEVICE,mark,elapsed,mixed
from env import Arena,Pool,HERE,D
from model import Policy,vocabulary
import rollout
import forecast233
import live
import critic,numerics,device,gradient_probe,value_check,branches
from rollout import Lane,collect,tensor,KINDS,draft
from version import engine_id,check_version
from watch import status,evaluate_window

clock=time.perf_counter

class Meter:
    def __init__(self):
        self.samples=[]
        self.done=threading.Event()
        self.worker=threading.Thread(target=self.read)
    def read(self):
        while not self.done.is_set():
            p=subprocess.run(['nvidia-smi','--query-gpu=utilization.gpu','--format=csv,noheader,nounits']+(['-i',gpu] if parallel else []),
                             capture_output=True,text=True)
            if p.stdout.strip().isdigit():
                self.samples.append((clock(),int(p.stdout)))
            self.done.wait(1)
    def __enter__(self):
        self.worker.start()
        return self
    def __exit__(self,*args):
        self.done.set()
        self.worker.join()

def load(file):
    c=torch.load(file,map_location='cpu',weights_only=True)
    check_version(c,file)
    return c

class HistoryCache:
    """LRU cache of expanded rival weights on DEVICE (avoids 186ms/step disk torch.load)."""
    def __init__(self,max_items=24):
        self.max_items=0 if CPU else max_items
        self.store={}
        self.order=[]
        self.hits=0
        self.misses=0
    def load_into(self,rival,path):
        if self.max_items<=0:
            rival.expand(load(path)['model'])
            return
        st=path.stat()
        key=(str(path),st.st_mtime_ns,st.st_size)
        cached=self.store.get(key)
        if cached is not None:
            self.hits+=1
            self.order.remove(key)
            self.order.append(key)
            with torch.no_grad():
                for p,q in zip(rival.parameters(),cached):
                    p.copy_(q)
            return
        self.misses+=1
        rival.expand(load(path)['model'])
        snap=[p.detach().clone() for p in rival.parameters()]
        if len(self.order)>=self.max_items:
            old=self.order.pop(0)
            del self.store[old]
        self.store[key]=snap
        self.order.append(key)

def emit(path,record):
    line=json.dumps(record,allow_nan=False,ensure_ascii=False)
    with path.open('a') as f:
        print(line,file=f)
    print(line,flush=True)

def save(run,net,opt,scaler,rng,state):
    path=run/f"step-{state['step']:08d}.pt"
    tmp=path.with_suffix('.tmp')
    torch.save(dict(model=net.state_dict(),optimizer=opt.state_dict(),scaler=scaler.state_dict(),
                    rng=rng.bit_generator.state,torch_rng=torch.get_rng_state(),
                    cuda_rng=None if CPU else torch.cuda.get_rng_state(),**forecast233.export(opt,True),**state,
                    **({'rank_rng':opt.parallel_rng} if parallel else {})),tmp)
    os.replace(tmp,path)
    if state.get('continuous'):
        weights=run/'weights.pt'
        tmp=weights.with_suffix('.tmp')
        torch.save(dict(model=net.state_dict(),**forecast233.export(opt,False),**{k:state[k] for k in
            ('engine_sha256','vocab','shape','size','step','games','elapsed','cpu','gpu_sum',
             'gpu_samples','decisions','discard','entropy_anchor') if k in state}),tmp)
        os.replace(tmp,weights)
    return path

def resume(c,net,opt,scaler,rng):
    add_suits='own_suit.weight' not in c['model']
    net.expand(c.pop('model'))
    original=c.pop('optimizer')
    if 'sources' not in c['vocab']:
        # 原参数在各组内的顺序不变。额外参数只追加到主组，保留独立价值组。
        group=original['param_groups'][0]['params']
        start=max(i for g in original['param_groups'] for i in g['params'])+1
        group.extend(range(start,start+len(list(net.public.parameters()))))
    if add_suits:
        # 两组向量注册在末尾，已有参数和独立价值组编号原样保留。
        start=max(i for g in original['param_groups'] for i in g['params'])+1
        original['param_groups'][0]['params'].extend([start,start+1])
    opt.load_state_dict(original)
    for param,state in opt.state.items():
        for key in ('exp_avg','exp_avg_sq','max_exp_avg_sq'):
            if key not in state: continue
            t=state[key]
            if t.shape!=param.shape:
                state[key]=torch.cat((t,torch.zeros_like(param[len(t):])),0)
    scale=c.pop('scaler')
    if scale and scaler.is_enabled():
        scaler.load_state_dict(scale)
    rng.bit_generator.state=c.pop('rng')
    torch.set_rng_state(c.pop('torch_rng'))
    cuda_rng=c.pop('cuda_rng')
    if not CPU and cuda_rng is not None:
        torch.cuda.set_rng_state(cuda_rng)
    c['vocab']=net.vocab
    return c

def update(net,opt,scaler,data,hp,beta,losses,times,eager_net=None):
    x,m,a,old,v,z=data
    if hp.get('joint') and not hp.get('partition'):
        bp=x[:,D-1]>0
        ids=hp['ids']
        layout_hp=hp
        if parallel:
            # The value-row selector owns a separate, deterministic generator.
            seed=np.random.SeedSequence([hp['seed'],hp['step'],hp['wave'],parallel.rank])
            layout_hp=dict(hp,wave=int(seed.generate_state(1)[0]))
        keep,advantages=branches.layout(data,ids,layout_hp)
        if 'forecaster' in hp:
            hp['forecast_labels']=torch.cat(hp['forecast_rows'])[~bp]
        for flag in (False,True):
            subset=tuple(t[bp==flag] for t in data)
            if parallel or len(subset[0]):
                yield from update(net,opt,scaler,subset,dict(hp,partition=True,bp=flag,membership=ids[bp==flag]//2,value_rows=keep[bp==flag],advantages=advantages[bp==flag]),beta,losses,times,eager_net=eager_net)
        return
    if parallel:
        yield from parallel.update(net,eager_net if eager_net is not None else net,opt,scaler,data,hp,beta,losses,times)
        return
    adv=hp.get("advantages",z-v)
    adv=(adv-adv.mean())/(adv.std()+1e-6)
    forecast=not hp.get('bp') and 'forecaster' in hp
    base_net=eager_net if eager_net is not None else net
    grad_params=[p for p in base_net.parameters() if p.requires_grad]
    use_scaler=scaler.is_enabled()
    mb=hp['minibatch']
    part_begin=mark()
    for _ in range(hp['epochs']):
        for k in branches.batches(hp.get('membership',a),mb,hp.get('method') in ('D','E')):
            active_net=net if len(k)==mb else base_net
            if not use_scaler:
                if hp.get('mark_cudagraph'):
                    torch.compiler.cudagraph_mark_step_begin()
                with mixed(rollout.AMP):
                    if forecast:
                        lp,val,features=active_net(x[k],m[k],False,forecast=True)
                    else:
                        lp,val=active_net(x[k],m[k],hp.get('bp',False))
                ratio=(lp.gather(1,a[k,None]).flatten()-old[k]).exp()
                clipped=ratio.clamp(1-hp['clip'],1+hp['clip'])
                policy=-torch.minimum(ratio*adv[k],clipped*adv[k]).mean()
                errors=(val-z[k]).square()
                if hp.get('method') in ('B','C','E'):
                    enabled=hp['value_rows'][k]
                    value=(errors*enabled).sum()/enabled.sum().clamp_min(1)
                else: value=errors.mean()
                entropy=-(lp.exp()*lp).sum(1).mean()
                if hp.get('imitation'):
                    policy=-lp.gather(1,a[k,None]).mean()
                    loss=policy
                else:
                    loss=policy+hp['value']*value-beta*entropy
                if forecast:
                    loss=loss+forecast233.auxiliary(features,hp['forecast_labels'][k],hp)
                opt.zero_grad(set_to_none=True)
                loss.backward()
                if hp.get('method')=='F':
                    norms=[torch.nn.utils.clip_grad_norm_(g['params'],hp['gradNorm']) for g in opt.param_groups]
                    norm=torch.stack(norms).norm()
                else:
                    norm=torch.nn.utils.clip_grad_norm_(grad_params,hp['gradNorm'])
                if forecast:forecast233.step_head(hp)
                opt.step()
            else:
                # 溢出时保持同一组索引、策略、目标和优化器，降低缩放后重新计算。
                retries=0
                while True:
                    with mixed(rollout.AMP):
                        lp,val=active_net(x[k],m[k],hp.get('bp',False))
                    ratio=(lp.gather(1,a[k,None]).flatten()-old[k]).exp()
                    clipped=ratio.clamp(1-hp['clip'],1+hp['clip'])
                    policy=-torch.minimum(ratio*adv[k],clipped*adv[k]).mean()
                    errors=(val-z[k]).square()
                    if hp.get('method') in ('B','C','E'):
                        enabled=hp['value_rows'][k]
                        value=(errors*enabled).sum()/enabled.sum().clamp_min(1)
                    else: value=errors.mean()
                    entropy=-(lp.exp()*lp).sum(1).mean()
                    if hp.get('imitation'):
                        policy=-lp.gather(1,a[k,None]).mean()
                        loss=policy
                    else:
                        loss=policy+hp['value']*value-beta*entropy
                    opt.zero_grad(set_to_none=True)
                    scaler.scale(loss).backward()
                    scaler.unscale_(opt)
                    if hp.get('method')=='F':
                        norms=[torch.nn.utils.clip_grad_norm_(g['params'],hp['gradNorm']) for g in opt.param_groups]
                        norm=torch.stack(norms).norm()
                    else:
                        norm=torch.nn.utils.clip_grad_norm_(grad_params,hp['gradNorm'])
                    if torch.isfinite(norm):
                        break
                    before=scaler.get_scale()
                    if device.tier=='full' or not scaler.is_enabled() or before<=1 or not torch.isfinite(loss):
                        raise FloatingPointError(f'non-finite update at step {hp["step"]+1}, scale={before}')
                    scaler.update()
                    after=scaler.get_scale()
                    if not 0<after<before:
                        raise FloatingPointError('non-finite gradient norm without scaler overflow')
                    retries+=1
                    print('UPDATE_RETRY',hp['step']+1,'wave',hp['wave'],'bp',hp.get('bp'),len(k),before,'->',after,flush=True)
                scaler.step(opt)
                scaler.update()
                if retries:
                    print('UPDATE_RECOVERED',hp['step']+1,'wave',hp['wave'],'bp',hp.get('bp'),len(k),'retries',retries,'norm',float(norm),flush=True)
            losses.append(torch.stack((policy.detach(),value.detach(),norm.nan_to_num(posinf=0),
                                       (~torch.isfinite(norm)).float())))
            if hp.get('value_curve') is not None:
                hp['value_curve'].append((hp['wave'],hp.get('bp',False),len(k),value.detach()))
            if hp.get('bp'):
                hp['bp_rows'].append((len(k),torch.stack((entropy.detach(),loss.detach(),
                    policy.detach(),value.detach(),(~torch.isfinite(norm)).float()))))
            yield
    times.append((part_begin,mark()))

def precision(net,model,e,pool):
    plan,_=pool.deal(np.random.default_rng(3921),e.n)
    e.reset(plan,np.arange(750100,750100+e.n))
    x,m=tensor(e.x),tensor(e.mask).bool()
    start=clock()
    with torch.no_grad():
        ref,rv=net(x,m)
        with mixed(rollout.AMP):
            lp,v=model(x,m)
        dp=float((ref.exp()-lp.exp()).abs().max())
        dv=float((rv-v).abs().max())
        print('FP32 vs',rollout.AMP,e.n,'max delta prob',dp,'value',dv,
              'illegal mass',float(lp.exp()[~m].sum()),flush=True)
        assert torch.isfinite(lp).all() and torch.isfinite(v).all()
        assert not lp.exp()[~m].any() and max(dp,dv)<=.02
    return clock()-start

def train(args):
    primary=not parallel or parallel.leader
    torch.set_num_threads(1)
    torch.set_num_interop_threads(1)
    cli_minibatch=args.minibatch
    cfg=live.options(args)
    if cli_minibatch is not None:
        args.minibatch=cli_minibatch
    hp=json.loads((HERE/'ppo.json').read_text())
    if 'opponents' in cfg: hp['opponents']=cfg['opponents']
    if 'entropy' in cfg: hp['entropy']=cfg['entropy']
    hp['joint']=args.bp
    names=KINDS
    if args.bp and 'method' not in cfg and 'trial' not in cfg:
        # 非持续模式无 settings.json，联合训练仍按原分组方法执行。
        cfg['method']=json.loads((HERE/'long.json').read_text())['method']
    for name in ('precision','epochs','compile','minibatch'):
        value=getattr(args,name)
        if value is not None:
            hp[name]=value
    if CPU:
        hp['precision']='float32'
    elif args.continuous and args.precision is None:
        hp['precision']='float16'
    torch.set_float32_matmul_precision('high' if (args.tf32 or hp['precision']=='bfloat16') else 'highest')
    rollout.AMP=getattr(torch,hp['precision'])
    hp['split_forward']=args.split_forward
    hp['waves']=args.waves
    if args.batch is not None:
        hp['batch']=args.batch
    if args.lanes is not None:
        hp['lanes']=args.lanes
    if args.threads is not None:
        hp['threads']=args.threads
    if args.scale_lr: hp['lr']*=(hp['minibatch']/256)**.5
    if args.infer_batch is not None:
        hp['batch']=args.infer_batch*hp['waves']*hp['lanes']
    torch.manual_seed(hp['seed'])
    rng=np.random.default_rng(hp['seed'])
    pool=Pool()
    run=args.run.resolve()
    if primary:
        run.mkdir(parents=True,exist_ok=True)
    saved=load(args.resume) if args.resume else None
    initial=torch.load(args.init_weights,map_location='cpu',weights_only=True) if args.init_weights and not saved else None
    previous=(saved or (initial if args.carry_progress else None) or {}).pop('rank_rng',None)
    vocab=vocabulary(pool,(saved or initial or {}).get('vocab'))
    shape=(saved or initial or {}).get('shape',hp['sizes'][args.size])
    net=Policy(shape,vocab).to(DEVICE)
    if initial:
        print('weights only',args.init_weights,initial['engine_sha256'],'->',engine_id(),flush=True)
        net.expand(initial['model'])
        if not args.carry_progress: initial=None
    opt=torch.optim.AdamW(net.parameters(),lr=hp['lr'],weight_decay=0.,fused=not CPU)
    scaler=torch.amp.GradScaler('cuda',init_scale=1024.,enabled=rollout.AMP==torch.float16)
    state=dict(engine_sha256=engine_id(),continuous=args.continuous,step=0,games=0,discard=0,decisions=0,elapsed=0.,
               cpu=0.,gpu_sum=0,gpu_samples=0,shape=shape,vocab=vocab,size=args.size)
    if initial and args.carry_progress:
        for field in ('step','games','decisions','elapsed','discard','cpu','gpu_sum','gpu_samples','entropy_anchor'):
            if field in initial: state[field]=initial[field]
        print('progress',state['step'],state['games'],state.get('entropy_anchor'),flush=True)
        print('vocabulary', {key:(len(initial['vocab'].get(key,[])),len(table),table[len(initial['vocab'].get(key,[])):])
                              for key,table in vocab.items()},flush=True)
        if 'rng' in initial:
            rng.bit_generator.state=initial['rng']
            torch.set_rng_state(initial['torch_rng'])
            if not CPU and initial['cuda_rng'] is not None: torch.cuda.set_rng_state(initial['cuda_rng'])
        if primary and os.getenv('SEER_PREVIOUS'):
            live.import_pool(os.environ['SEER_PREVIOUS'],run,net,copy.deepcopy(net),
                             initial['engine_sha256'],state['engine_sha256'])
        del initial
    branch_method=cfg.get('trial',{}).get('method',cfg.get('method'))
    split_groups=bool(saved and len(saved['optimizer']['param_groups'])>1)
    if split_groups:
        critic.separate(opt,net,branch_method)
    if saved:
        state=resume(saved,net,opt,scaler,rng)
        if 'lr' in cfg:
            hp['lr']=cfg['lr']
            for group in opt.param_groups:
                group['lr']=hp['lr']
        elif args.scale_lr:
            for group in opt.param_groups:
                group['lr']=hp['lr']
        else:
            hp['lr']=opt.param_groups[0]['lr']
        state['continuous']=args.continuous
        print('resumed',args.resume,state['step'],state['games'],state['decisions'],'lr',hp['lr'],'method',cfg.get('method',hp.get('method')),flush=True)
    elif not parallel:
        save(run,net,opt,scaler,rng,state)
    if not split_groups and branch_method in ('E','F'):
        # 独立初始化不能消耗正式选人、动作或小批随机流。
        with torch.random.fork_rng():
            critic.separate(opt,net,branch_method)
    trial=cfg.get('trial')
    if cfg.get('method'): hp['method']=cfg['method']
    if trial:
        hp['method']=trial['method']
        begin_step=trial['start']
        baseline=trial['coefficients']
    if branch_method in ('E','F'):
        print('CRITIC',branch_method,[(sum(p.numel() for p in g['params']),g['lr']) for g in opt.param_groups],flush=True)
    forecast233.configure(hp,net,opt,state,state.pop('forecast233',None))
    if parallel:
        parallel.initialize(net,opt,rng,state,hp['seed'],previous)
        if primary and not saved:
            save(run,net,opt,scaler,rng,state)
        parallel.dist.barrier()
    actor=copy.deepcopy(net).eval()
    rival=copy.deepcopy(net).eval()
    if args.fp8 and not CPU:
        from torchao.float8 import convert_to_float8_training, Float8LinearConfig
        fp8_cfg=Float8LinearConfig()
        convert_to_float8_training(net.encoder,config=fp8_cfg)
        convert_to_float8_training(actor.encoder,config=fp8_cfg)
        convert_to_float8_training(rival.encoder,config=fp8_cfg)
        print('FP8_ENABLED encoder linear layers converted (dynamic tensorwise)',flush=True)
    if cfg.get('practice'):
        from legacy import Policy as First
        with torch.random.fork_rng():
            v1=First()
            first=torch.load(HERE.parent/'step-00001409.pt',map_location='cpu',weights_only=True)
            v1.load_state_dict(first['model'])
            object.__setattr__(rival,'v1_policy',v1.to(DEVICE).eval())
            v1_step=first['step']
            print('LEGACY_OPPONENT',v1_step,flush=True)
    teacher=None
    if args.teacher:
        from evaluate import policy
        teacher=policy(args.teacher,pool)
        print('imitation teacher',args.teacher,flush=True)
    params=sum(t.numel() for t in net.parameters())
    cores=len(os.sched_getaffinity(0))
    print('device','cpu' if CPU else torch.cuda.get_device_name(),'cores',cores,'params',params,'shape',shape,
          'engine',state['engine_sha256'],'config',hp,flush=True)
    compile_mode=args.compile_mode
    if compile_mode is None:
        compile_mode='both_dynamic' if hp['compile'] else 'none'
    if compile_mode=='none':
        compiled=actor
        compiled_rival=rival
        learner=net
    elif compile_mode=='update':
        compiled=actor
        compiled_rival=rival
        learner=torch.compile(net,dynamic=False)
    elif compile_mode=='update_reduce':
        compiled=actor
        compiled_rival=rival
        learner=torch.compile(net,dynamic=False,mode='reduce-overhead')
        hp['mark_cudagraph']=True
    elif compile_mode=='opt_v2':
        torch._dynamo.config.cache_size_limit=32
        compiled=torch.compile(actor,dynamic=False)
        object.__setattr__(compiled,'_buckets',(384,768,1280,1792,2048))
        object.__setattr__(compiled,'_min_bucket',128)
        compiled_rival=torch.compile(rival,dynamic=False)
        object.__setattr__(compiled_rival,'_buckets',(256,384,512))
        object.__setattr__(compiled_rival,'_min_bucket',96)
        learner=torch.compile(net,dynamic=False)
    elif compile_mode=='both_bucket':
        compiled=torch.compile(actor,dynamic=False)
        compiled._buckets=(64,128,256,512,1024,2048,4096)
        compiled_rival=torch.compile(rival,dynamic=False)
        compiled_rival._buckets=(64,128,256,512,1024,2048,4096)
        learner=torch.compile(net,dynamic=False)
    elif compile_mode=='both_reduce':
        compiled=torch.compile(actor,dynamic=False,mode='reduce-overhead')
        compiled._buckets=(64,128,256,512,1024,2048,4096)
        compiled_rival=torch.compile(rival,dynamic=False,mode='reduce-overhead')
        compiled_rival._buckets=(64,128,256,512,1024,2048,4096)
        learner=torch.compile(net,dynamic=False,mode='reduce-overhead')
        hp['mark_cudagraph']=True
    else:
        compiled=torch.compile(actor,dynamic=True)
        compiled_rival=rival
        learner=torch.compile(net,dynamic=True)
    n=hp['batch']//(hp['waves']*hp['lanes'])
    use_probe=(not args.no_probe) and (hp['precision']=='float16') and (not CPU)
    with ExitStack() as stack:
        envs=[stack.enter_context(Arena(pool,n,min(cores,hp['threads']))) for _ in range(hp['lanes'])]
        worker=stack.enter_context(ThreadPoolExecutor(1))
        if args.continuous and use_probe:
            test_env=envs[0] if n==512 else stack.enter_context(Arena(pool,512,min(cores,hp['threads'])))
            if primary:
                numerics.select(actor,test_env,pool,state['step'],'startup',run)
            if parallel:
                device.tier=parallel.broadcast(device.tier)
        elif not use_probe and not CPU:
            print('precision',hp['precision'],'tf32',torch.get_float32_matmul_precision(),'compile_mode',compile_mode,'split_forward',hp['split_forward'],'waves',hp['waves'],flush=True)
        else:
            print('inference warmup',precision(actor,compiled,envs[0],pool),flush=True)
        # 编译反向图时只求导，不更新参数、不推进随机发牌。
        if compile_mode!='none':
            # 用正式 minibatch 形状预热静态编译（对战 + BP 各一次），避免正式步卡编译
            mb=hp['minibatch']
            wx=torch.zeros((mb,envs[0].x.shape[1]),device=DEVICE,dtype=torch.float32)
            wm=torch.ones((mb,envs[0].mask.shape[1]),device=DEVICE,dtype=torch.bool)
            for bp_flag in ((False,True) if args.bp else (False,)):
                with mixed(rollout.AMP):
                    if (not bp_flag) and ('forecaster' in hp):
                        lp,v,_=learner(wx,wm,False,forecast=True)
                    else:
                        lp,v=learner(wx,wm,bp_flag)
                (v.mean()+lp.exp().square().mean()).backward()
                opt.zero_grad(set_to_none=True)
            if compile_mode=='opt_v2':
                with torch.no_grad(), mixed(rollout.AMP):
                    for cm_m in (compiled,compiled_rival):
                        for b in cm_m._buckets:
                            if b<=n:
                                cm_m(torch.zeros((b,envs[0].x.shape[1]),device=DEVICE,dtype=torch.float32),
                                     torch.ones((b,envs[0].mask.shape[1]),device=DEVICE,dtype=torch.bool))
            del wx,wm
            if not CPU: torch.cuda.synchronize()
        else:
            x,m=tensor(envs[0].x),tensor(envs[0].mask).bool()
            with mixed(rollout.AMP):
                lp,v=learner(x,m)
            (v.mean()+lp.exp().square().mean()).backward()
            opt.zero_grad(set_to_none=True)
            if not CPU: torch.cuda.synchronize()
        meter=None if CPU else stack.enter_context(Meter())
        last_save=clock()
        due=clock()+args.behavior_seconds
        latest=run/'behavior/latest.json'
        if primary and args.continuous and state['step']:
            first=next(iter(sorted(run.glob('step-*.pt'))),args.resume)
            last=json.loads(latest.read_text())['utc'] if latest.exists() else first.stat().st_mtime
            due=clock()+max(0,args.behavior_seconds-(time.time()-last))
        tail=live.recent(run,state['step']) if args.continuous and primary else None
        rival_cache=HistoryCache(max_items=24)
        net_params=list(net.parameters())
        actor_params=list(actor.parameters())
        def sync_actor():
            with torch.no_grad():
                torch._foreach_copy_(actor_params,net_params)
        async_pipe=bool(args.async_pipeline and hp['waves']==1 and (not trial) and (teacher is None))
        in_flight=None
        pipe_wall_prev=clock()
        pipe_cpu_prev=time.process_time()
        if async_pipe:
            print('ASYNC_INTERLEAVE_ENABLED single-thread 1-step lag PPO',flush=True)
        def finalize_interleaved(job,force_save=False):
            nonlocal last_save,due,pipe_wall_prev,pipe_cpu_prev
            gen,ctx=job
            for _ in gen:
                pass
            loss_t=torch.stack(ctx['losses'])
            means_j=loss_t[:,:2].mean(0).tolist()
            skipped_j=int(loss_t[:,3].sum())
            if skipped_j and not scaler.is_enabled():
                raise FloatingPointError(f'non-finite gradient norm in {hp["precision"]} at step {state["step"]+1} (count={skipped_j})')
            if not CPU: torch.cuda.synchronize()
            end_j=clock()
            cpu_now=time.process_time()
            wall_j=end_j-pipe_wall_prev
            cpu_j=cpu_now-pipe_cpu_prev
            samples_j=[] if CPU else [u for t,u in meter.samples if pipe_wall_prev<=t<=end_j]
            if not CPU: meter.samples.clear()
            pipe_wall_prev=end_j
            pipe_cpu_prev=cpu_now
            state['gpu_samples']+=len(samples_j)
            state['gpu_sum']+=sum(samples_j)
            state['cpu']+=cpu_j
            state['elapsed']+=wall_j
            state['step']+=1
            for key in ('games','discard','decisions'):
                state[key]+=sum(s[key] for s in ctx['stats'])
            total_j=state['elapsed']
            dps_j=state['decisions']/total_j
            entropy_j=sum(s['entropy']*s['samples'] for s in ctx['stats'])/sum(s['samples'] for s in ctx['stats'])
            row_j=dict(**{k:v for k,v in state.items() if k!='vocab'},
                seconds=wall_j,params=params,entropy=entropy_j,imitation=False,
                epochs=hp['epochs'],precision=hp['precision'],compiled=(compile_mode!='none'),rate=args.rate,
                update_samples=sum(s['samples'] for s in ctx['stats'])*hp['epochs'],
                forward_rows=sum(s['forward_rows'] for s in ctx['stats']),
                peak_mib=None if CPU else torch.cuda.max_memory_allocated()/2**20,
                reserved_mib=None if CPU else torch.cuda.max_memory_reserved()/2**20,
                simulation=sum(s['simulation'] for s in ctx['stats']),inference=sum(s['inference'] for s in ctx['stats']),
                update=elapsed(ctx['times']),async_pipeline=True,
                batch=hp['batch'],lanes=hp['lanes'],threads=min(cores,hp['threads']),infer_batch=n,coefficient=ctx['beta'],history=ctx['history'],
                fresh_value_mse=value_check.health(ctx['waves']),loss=means_j,skipped=skipped_j,dps=dps_j,gps=state['games']/total_j,
                decisions_per_unit=None if CPU or not args.rate else dps_j*3600/args.rate,cpu_busy=100*state['cpu']/cores/total_j,
                gpu_busy=state['gpu_sum']/state['gpu_samples'] if state['gpu_samples'] else None,
                lr=hp['lr'],minibatch=hp['minibatch'],
                pool_ids=pool.ids.tolist(),carry=ctx['carried'].tolist(),picks=ctx['drafted'].tolist(),
                official_games=ctx['official_games'],official_carry=ctx['official'].tolist(),
                public_width=envs[0].x.shape[1]-D,
                precision_mode=device.tier if not CPU else 'cpu',joint=args.bp,bp=live.bp_stats(ctx['upd_hp'].get('bp_rows',[])),
                gpu_readings=samples_j,batches=ctx['stats'],opponents=ctx['opponents'],unknown=ctx['unknown'])
            row_j['opponent_games']=dict(zip(names,ctx['actual_mix'].tolist()))
            if os.getenv('SEER_SAMPLE_CLOCK'):
                row_j['sampling_seconds']=ctx['sampling']
            row_j['combined']=cfg.get('combined',False)
            if hp.get('method'): row_j['method']=hp['method']
            if cfg.get('value_baseline'):
                row_j['fresh_value_mse'].update(branches.summary(ctx['waves'],ctx['groups'],cfg['value_baseline']))
            if 'forecaster' in hp:
                row_j['forecast_loss']=float(torch.stack(ctx['upd_hp']['forecast_losses']).mean())
                row_j['forecast_masked_targets']=int(torch.stack(ctx['upd_hp']['forecast_rejected']).sum())
            emit(run/'train.jsonl',row_j)
            if args.continuous:
                live.observe(run,tail,row_j)
            status(run,state,wall_j,ctx['stats'],samples_j,row_j['unknown'])
            del ctx['waves'],ctx['groups'],ctx['losses'],ctx['times']
            if force_save or (not args.continuous and state['step']%hp['saveEvery']==0) or clock()-last_save>=args.save_seconds:
                save(run,net,opt,scaler,rng,state)
                last_save=clock()
        def requested_stop():
            if args.continuous and 'QUEUE' in os.environ and 'TASKDIR' in os.environ:
                work=Path(os.environ['QUEUE'])
                logs=Path(os.environ['TASKDIR'])/'logs'
                if any(not (logs/(f.name+'.rc')).exists() for f in work.glob('bench-*.sh')):
                    print('save complete batch before queued GPU experiment',flush=True)
                    return True
            if (run/'STOP').exists() or any((Path(os.environ[k])/'STOP').exists() for k in ('QUEUE','TASKDIR') if k in os.environ):
                print('stop file, finish at complete batch',flush=True)
                return True
            if os.environ.get('LEASE_TARGET') and time.time()>=float(os.environ['LEASE_TARGET'])-180:
                print('save before lease renewal',flush=True)
                return True
            return False

        early=False
        while True:
            if primary:
                step=state['step']+int(in_flight is not None)
                stop=(early or step>=args.until or (trial and state['step']>=begin_step+40)
                      or (not args.continuous and (state['elapsed']>=args.seconds or
                          (not args.time_only and state['games']>=args.games))) or requested_stop())
            if parallel:
                if primary:
                    files=sorted((run/'history').glob('step-*.pt'))+sorted(run.glob('step-*.pt'))
                    control=(stop,state['step'],state['games'],state['elapsed'],device.tier,files)
                stop,state['step'],state['games'],state['elapsed'],device.tier,files=parallel.broadcast(control if primary else None)
            if stop: break
            start=clock()
            cpu=time.process_time()
            if not async_pipe:
                sync_actor()
            elif in_flight is None:
                sync_actor()
            if not parallel:
                files=sorted((run/'history').glob('step-*.pt'))+sorted(run.glob('step-*.pt'))
            if cfg.get('practice'):
                files=sorted(files,key=lambda p:p.name)[-20:]
            elif cfg.get('recent_history_prob') and len(files)>20:
                window=int(cfg.get('recent_history_window',20))
                if rng.random()<float(cfg['recent_history_prob']):
                    files=sorted(files,key=lambda p:p.name)[-window:]
            past=files[int(rng.integers(len(files)))]
            rival_cache.load_into(rival,past)
            schedule=hp['entropy']
            beta=live.coefficient(schedule,state,tail) if primary else None
            if parallel:
                beta=parallel.broadcast(beta)
                hp['kl_rows']=[]
            if cfg.get('late_opponents') and state['games']>=cfg['change_at']:
                hp['opponents']=cfg['late_opponents']
            hp['bp_rows']=[]
            audit_file=run/'value-start'
            auditing=primary and audit_file.exists() and state['step'] in range(int(audit_file.read_text()),int(audit_file.read_text())+2)
            hp['value_trace']=[] if auditing else None
            hp['value_curve']=[] if auditing else None
            imitating=teacher is not None and state['elapsed']<args.imitate_seconds
            hp['imitation']=imitating
            losses=[]
            times=[]
            stats=[]
            pending=None
            carried=np.zeros(len(pool.ids),np.int64)
            drafted=np.zeros_like(carried)
            official=np.zeros_like(carried)
            official_games=0
            actual_mix=np.zeros(len(names),np.int64)
            sampling=0.
            # 保留两波原始正式样本。只在首个实测或到达半小时边界时求额外梯度。
            waves=[]
            groups=[]
            eff_step=state['step']+(1 if in_flight is not None else 0)
            eff_games=state['games']+(in_flight[1]['batch_games'] if in_flight is not None else 0)
            hp['step']=eff_step
            probe_start=primary and args.continuous and use_probe and not (run/'gradient-rule.json').exists()
            if probe_start:
                initial_scale=scaler.get_scale()
            for wave in range(hp['waves']):
                sample_start=clock()
                lanes=[]
                hp['groups']=[]
                if 'forecaster' in hp:
                    hp['forecast_rows']=[]
                    hp['forecast_losses']=[]
                    hp['forecast_rejected']=[]
                for e in envs:
                    mix=hp['opponents']
                    kinds=rng.choice([names.index(k) for k in mix],n,p=list(mix.values()))
                    if cfg.get('practice'):
                        # 历史席按 1/4 概率抽第一版，其余用最近 20 档中的本批对手。
                        old=np.flatnonzero(kinds==rollout.HISTORY)
                        kinds[old[rng.random(len(old))<.25]]=rollout.V1
                    actual_mix+=np.bincount(kinds,minlength=len(names))
                    other=np.where(kinds==0,-1,rng.integers(2,size=n))
                    records=[]
                    if args.bp:
                        (plan,_),records,board=draft(pool,n,rng,compiled,compiled_rival,other,kinds,True,split_forward=hp['split_forward'],games=eff_games)
                        valid_rules=(board.levels==pool.rules.membership[pool.rules.labels]).all(1)
                        official_games+=int(valid_rules.sum())
                        official+=np.bincount(board.teams[valid_rules].ravel(),minlength=len(pool.ids))
                        carried+=np.bincount(board.teams.ravel(),minlength=len(pool.ids))
                        drafted+=np.bincount(board.order.ravel(),minlength=len(pool.ids))
                    else:
                        plan,_=pool.deal(rng,n,training=True)
                    seeds=rng.integers(1,2**31,n,dtype=np.uint32)
                    lanes.append(Lane(e,plan,seeds,other,kinds,hp,records))
                results=collect(lanes,worker,teacher if imitating else compiled,compiled_rival,True,updates=(in_flight[0] if (async_pipe and in_flight is not None) else pending))
                sampling+=clock()-sample_start
                stats.extend(s for _,s in results)
                data=tuple(torch.cat(z) for z in zip(*(r[0] for r in results)))
                del results
                waves.append(data)
                meta=tuple(torch.cat(z) for z in zip(*hp['groups']))
                groups.append(meta)
                if async_pipe:
                    if in_flight is not None:
                        finalize_interleaved(in_flight)
                        in_flight=None
                    sync_actor()
                    upd_hp=dict(hp,wave=0,ids=meta[0],step=eff_step,bp_rows=[])
                    if 'forecaster' in hp:
                        upd_hp['forecast_rows']=hp['forecast_rows']
                        upd_hp['forecast_losses']=[]
                        upd_hp['forecast_rejected']=[]
                    upd_losses=[]
                    upd_times=[]
                    gen=update(learner,opt,scaler,data,upd_hp,beta,upd_losses,upd_times,eager_net=net)
                    in_flight=(gen,dict(
                        losses=upd_losses,times=upd_times,upd_hp=upd_hp,stats=stats,waves=waves,groups=groups,
                        beta=beta,history=str(past.relative_to(run)),carried=carried,drafted=drafted,
                        official_games=official_games,official=official,opponents=dict(hp['opponents']),
                        unknown=Arena.missing(envs),actual_mix=actual_mix,sampling=sampling,
                        batch_games=sum(s['games'] for s in stats)))
                    continue
                if cfg.get('combined') and hp['waves']==2:
                    if wave==1:
                        data=tuple(torch.cat(pieces) for pieces in zip(*waves))
                        ids=torch.cat((groups[0][0],groups[1][0]+2*n*len(envs)))
                        pending=update(learner,opt,scaler,data,dict(hp,wave=0,ids=ids),beta,losses,times,eager_net=net)
                else:
                    pending=update(learner,opt,scaler,data,dict(hp,wave=wave,ids=meta[0]),beta,losses,times,eager_net=net)
            if async_pipe:
                continue
            for _ in pending:
                pass
            del data
            loss=torch.stack(losses)
            means=loss[:,:2].mean(0).tolist()
            skipped=int(loss[:,3].sum())
            if skipped and not scaler.is_enabled():
                raise FloatingPointError(f'non-finite gradient norm in {hp["precision"]} at step {state["step"]+1} (count={skipped})')
            if not CPU: torch.cuda.synchronize()
            end=clock()
            seconds=end-start
            samples=[] if CPU else [u for t,u in meter.samples if start<=t<=end]
            if not CPU: meter.samples.clear()
            if parallel:
                summary={}
                local_rows=sum(s['samples'] for s in stats)
                if local_rows and (trial or cfg.get('value_baseline')):
                    summary=branches.summary(waves,groups,baseline if trial else cfg['value_baseline'])
                stats,unknown,health,extra,samples,seconds,carried,drafted,official,official_games,actual_mix=parallel.report(
                    net,opt,state['step']+1,rng,hp,stats,Arena.missing(envs),value_check.health(waves) if local_rows else None,summary,
                    samples,seconds,carried,drafted,official,official_games,actual_mix,str(past.relative_to(run)))
                if not primary:
                    del waves
                    continue
            state['gpu_samples']+=len(samples)
            state['gpu_sum']+=sum(samples)
            state['cpu']+=time.process_time()-cpu
            state['elapsed']+=seconds
            state['step']+=1
            for key in ('games','discard','decisions'):
                state[key]+=sum(s[key] for s in stats)
            total=state['elapsed']
            dps=state['decisions']/total
            entropy=sum(s['entropy']*s['samples'] for s in stats)/sum(s['samples'] for s in stats)
            row=dict(**{k:v for k,v in state.items() if k!='vocab'},
                seconds=seconds,params=params,entropy=entropy,imitation=imitating,
                epochs=hp['epochs'],precision=hp['precision'],compiled=(compile_mode!='none'),rate=args.rate,
                update_samples=sum(s['samples'] for s in stats)*hp['epochs'],
                forward_rows=sum(s['forward_rows'] for s in stats),
                peak_mib=None if CPU else torch.cuda.max_memory_allocated()/2**20,
                reserved_mib=None if CPU else torch.cuda.max_memory_reserved()/2**20,
                simulation=sum(s['simulation'] for s in stats),inference=sum(s['inference'] for s in stats),
                update=elapsed(times),
                batch=hp['batch'],lanes=hp['lanes'],threads=min(cores,hp['threads']),infer_batch=n,coefficient=beta,history=str(past.relative_to(run)),
                fresh_value_mse=health if parallel else value_check.health(waves),loss=means,skipped=skipped,dps=dps,gps=state['games']/total,
                decisions_per_unit=None if CPU or not args.rate else dps*3600/args.rate,cpu_busy=100*state['cpu']/cores/total,
                gpu_busy=state['gpu_sum']/state['gpu_samples'] if state['gpu_samples'] else None,
                lr=hp['lr'],minibatch=hp['minibatch'],
                pool_ids=pool.ids.tolist(),carry=carried.tolist(),picks=drafted.tolist(),
                official_games=official_games,official_carry=official.tolist(),
                public_width=envs[0].x.shape[1]-D,
                precision_mode=device.tier if not CPU else 'cpu',joint=args.bp,bp=live.bp_stats(hp['bp_rows']),
                gpu_readings=samples,batches=stats,opponents=hp['opponents'],unknown=unknown if parallel else Arena.missing(envs))
            row['opponent_games']=dict(zip(names,actual_mix.tolist()))
            if os.getenv('SEER_SAMPLE_CLOCK'):
                row['sampling_seconds']=sampling
            row['combined']=cfg.get('combined',False)
            if cfg.get('practice'):
                row['history_pool']=[p.name for p in files]
                row['v1_step']=v1_step
            if hp.get('method'): row['method']=hp['method']
            if not parallel and cfg.get('value_baseline'):
                row['fresh_value_mse'].update(branches.summary(waves,groups,cfg['value_baseline']))
            if trial:
                row['method']=hp['method']
                row['optim_groups']=[(sum(p.numel() for p in g['params']),g['lr']) for g in opt.param_groups]
                row['trial_batch']=state['step']-begin_step
                if not parallel: row['fresh_value_mse'].update(branches.summary(waves,groups,baseline))
                if hp['method']=='D' and row['trial_batch']==1:
                    branches.compare(net,actor,rival,pool,envs,hp,worker,rollout,waves,run)
            if 'forecaster' in hp:
                row['forecast_loss']=float(torch.stack(hp['forecast_losses']).mean())
                row['forecast_masked_targets']=int(torch.stack(hp['forecast_rejected']).sum())
            if parallel:
                row.update(extra,batch=hp['batch']*parallel.world)
            emit(run/'train.jsonl',row)
            if args.continuous and os.getenv('RETURN'):
                from watch import atomic
                atomic(Path(os.environ['RETURN'])/'batch.json',row)
                first_pid=Path(os.environ['RETURN'])/f'restart-{os.getpid()}.json'
                if not first_pid.exists(): atomic(first_pid,row)
                first=Path(os.environ['RETURN'])/('first-'+state['engine_sha256'][:12]+'.json')
                if not first.exists(): atomic(first,row)
            if args.continuous:
                live.observe(run,tail,row)
                for name,due_now in (('ten',state['elapsed']>=600),
                                     ('half',state['elapsed']>=3600 or state['games']>=1500000),
                                     ('final',state['elapsed']>=7200 or state['games']>=3000000)):
                    marker=run/(name+'.txt')
                    if due_now and not marker.exists():
                        snap=save(run,net,opt,scaler,rng,state)
                        marker.write_text(snap.name)
                        last_save=clock()
            status(run,state,seconds,stats,samples,row['unknown'])
            if auditing:
                save(run,net,opt,scaler,rng,state)
                last_save=clock()
                source=run/("step-%08d.pt"%(state['step']-1))
                value_check.audit(run,state['step'],hp,waves,net,source,actor,rival,pool,envs,worker,rollout,load)
            if probe_start:
                gradient_probe.probe(actor,waves,hp,beta,initial_scale,state['step']-1,run,'startup')
                numerics.select(actor,test_env,pool,state['step']-1,'probe',run)
            window_due=args.continuous and args.behavior_seconds>0 and clock()>=due
            if window_due and use_probe:
                gradient_probe.probe(net,waves,hp,beta,scaler.get_scale(),state['step'],run,'window')
                numerics.select(net,test_env,pool,state['step'],'window',run)
            del waves
            if window_due:
                path=save(run,net,opt,scaler,rng,state)
                last_save=clock()
                try:
                    evaluate_window(run,path,state)
                except Exception:
                    if parallel: raise
                    import traceback
                    traceback.print_exc()
                due+=args.behavior_seconds
            if args.teacher_at and state['elapsed']>=args.teacher_at and not (run/'teacher.txt').exists():
                selected=save(run,net,opt,scaler,rng,state)
                (run/'teacher.txt').write_text(selected.name)
            if trial and row['trial_batch']>=15 and len(tail)>=5 and all(x['fresh_value_mse']['all']>.93 for x in list(tail)[-5:]):
                print('TRIAL_EARLY',hp['method'],row['trial_batch'],row['fresh_value_mse'],flush=True)
                early=True
                continue
            if (not args.continuous and state['step']%hp['saveEvery']==0) or clock()-last_save>=args.save_seconds:
                save(run,net,opt,scaler,rng,state)
                last_save=clock()
        if not primary: return
        if in_flight is not None:
            finalize_interleaved(in_flight,force_save=True)
            in_flight=None
        path=run/f"step-{state['step']:08d}.pt"
        if not path.exists():
            save(run,net,opt,scaler,rng,state)
        print('final',path,state['games'],state['decisions'],state['elapsed'],flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--run',type=Path,required=True)
    p.add_argument('--resume',type=Path)
    p.add_argument('--carry-progress',action='store_true')
    p.add_argument('--init-weights',type=Path)
    p.add_argument('--continuous',action='store_true')
    p.add_argument('--behavior-seconds',type=float,default=1800.)
    p.add_argument('--size',choices=['debug','small','medium','large'],default='medium')
    p.add_argument('--bp',action='store_true')
    p.add_argument('--seconds',type=float,default=7200)
    p.add_argument('--save-seconds',type=float,default=180)
    p.add_argument('--time-only',action='store_true')
    p.add_argument('--games',type=int,default=3000000)
    p.add_argument('--until',type=int,default=float('inf'))
    p.add_argument('--teacher-at',type=float)
    p.add_argument('--teacher',type=Path)
    p.add_argument('--imitate-seconds',type=float,default=0.)
    p.add_argument('--precision',choices=('float16','bfloat16','float32'))
    p.add_argument('--epochs',type=int)
    p.add_argument('--minibatch',type=int)
    p.add_argument('--compile',action=argparse.BooleanOptionalAction)
    p.add_argument('--compile-mode',choices=('none','update','update_reduce','opt_v2','both_bucket','both_reduce','both_dynamic'))
    p.add_argument('--tf32',action='store_true')
    p.add_argument('--fp8',action='store_true')
    p.add_argument('--split-forward',action='store_true')
    p.add_argument('--no-probe',action='store_true')
    p.add_argument('--waves',type=int,default=2)
    p.add_argument('--async-pipeline',action='store_true')
    p.add_argument('--scale-lr',action='store_true')
    p.add_argument('--threads',type=int)
    p.add_argument('--infer-batch',type=int)
    p.add_argument('--batch',type=int)
    p.add_argument('--lanes',type=int)
    p.add_argument('--rate',type=float,required=not CPU)
    args=p.parse_args()
    if parallel:
        parallel.start(args)
    train(args)
    if parallel:
        parallel.dist.barrier()
        parallel.dist.destroy_process_group()
