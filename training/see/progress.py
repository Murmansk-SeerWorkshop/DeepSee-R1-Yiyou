"""最新一表，分阶段保存窗口曲线和逐只精灵的 BP 记录。"""
import csv,json,os,io
from datetime import datetime,timedelta,timezone
from pathlib import Path
CN=timezone(timedelta(hours=8))

def atomic_text(path,text):
    tmp=path.with_suffix(path.suffix+'.tmp')
    tmp.write_text(text)
    os.replace(tmp,path)

def pct(p):
    return '无样本' if p is None else f'{p:.2%}'

def render(target):
    records={}
    for path in sorted(target.glob('step-*/behavior.json')):
        r=json.loads(path.read_text())
        if 'board' in r:
            records[r['engine'],r['step']]=r
    data=sorted(records.values(),key=lambda r:r['utc'])
    if not data: return
    f,g=io.StringIO(),io.StringIO()
    writer,roster=csv.writer(f),csv.writer(g)
    writer.writerow(('北京时间,阶段,引擎,步,训练局数,训练秒,熵系数,窗口熵,BP更新样本,BP熵,BP损失,主动换人每局,主动换人率,被控用药率,被控换人率,可解时用解控药,换后被克制,脱离克制,到顶率,对一版胜,平,负,胜率,评测主动换人每局,评测被控用药率,评测到顶率,自对弈局数,每人每局用药,未受控药占比,未受控且体力高于七成用药次数,该项每人每局,该项占全部药,该情境用药率,解控药使用,受控解控药可用,可分组,未分组,剩1回合,剩至少2回合,可换,可选解控招,两者都有,至少一种,长控无换用解控药,长控无换,长控无换用解控药比例,长控无换无招用解控药,长控无换无招,选中最大差中位,选中随机中位,选中随机P95,首发最大差中位,首发随机中位,首发随机P95,对一版T1用药每局,对一版T1满血占比,对一版T025胜,对一版T025平,对一版T025负,对一版T025胜率,对一版T025主动换人每局,对一版T025受控用药率,对一版T025到顶率,对一版T025用药每局,对一版T025满血占比,对一版T025未结算,对一版种子数,旧档,档距秒,自战胜,自战平,自战负,自战得分,自战下界,自战上界,自战种子数,自战未结算').split(','))
    roster.writerow('北京时间,阶段,引擎,步,训练局数,编号,精灵,携带,被禁,选中,首发,实际出场,入队获胜,选中率_未禁,入队率_携带,被禁率_携带,首发率_入队,入队胜率'.split(',')+[label+x for label in ('选中','首发') for x in ('_对手编号','_有他时次数','_有他时分母','_无他时次数','_无他时分母','_有减无','_最大绝对差','_随机中位','_随机P95')])
    for r in data:
        local=datetime.fromtimestamp(r['utc'],CN).strftime('%Y-%m-%d %H:%M:%S')
        c,b=r['counts'],r['board']
        cure=c['cure_ctrl']/c['cure_available'] if c['cure_available'] else None
        weak=c['countered']/c['swap'] if c['swap'] else None
        key=[local,r['phase'],r['engine'],r['step'],r['games']]
        writer.writerow([*key,r['elapsed'],r['coefficient'],r['entropy'],r['bp_samples'],r['bp_entropy'],r['bp_loss'],
          r['swap_per_game'],r['swap_per_turn'],r['controlled_drug'],r['controlled_swap'],cure,weak,r['escape'],r['cap'],
          *r['wdl'],r['win_rate'],r['eval_switch_per_game'],r['eval_control']['drug_ctrl'],r['eval_cap'],
          b['n'],b['drug_per_game'],b['free_share'],b['counts']['healthy_free_drug'],b['healthy_per_game'],b['healthy_share'],b['healthy_rate'],*additions(r),*double(r),*prior_fields(r)])
        for p in b['pets']:
            roster.writerow([*key,*[p[k] for k in ('id','name','carry','ban','pick','lead','seen','win','selected','carried_pick','banned','first','team_win')],*by_pet(b,p['id'])])
    wdl=' / '.join(map(str,r['wdl']))
    bp=f"{r['bp_entropy']:.3f} / {r['bp_loss']:.3f}" if r['bp_samples'] else '尚未开启'
    doc=f"""# 训练进度

{low_text(r)}

{prior_text(r)}

北京时间 {local}，{r['phase']}，引擎 `{r['engine'][:12]}`。窗口覆盖第 {r['first_step']} 至 {r['step']} 步，累计有效训练 {r['elapsed']/3600:.2f} 小时。学习方窗口熵含已开启的 BP，BP 更新 {r['bp_samples']:,} 个样本，熵与损失为 {bp}。

|训练局数|窗口熵|主动换人/局|受控用药|受控换人|可解时解控|换后被克制|脱离克制|到 50 回合|对一版胜 / 平 / 负|胜率|
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|{r['games']:,}|{r['entropy']:.3f}|{r['swap_per_game']:.3f}|{pct(r['controlled_drug'])}|{pct(r['controlled_swap'])}|{pct(cure)}|{pct(weak)}|{pct(r['escape'])}|{pct(r['cap'])}|{wdl}|{pct(r['win_rate'])}|

诊断表中我方温度为 1.0，固定对手为第一版第 1409 步，{(sum(r['wdl'])+r['eval_discard'])//2} 种子各打两席，未结算 {r['eval_discard']} 局。对其每局主动换人 {r['eval_switch_per_game']:.3f} 次，被控用药 {pct(r['eval_control']['drug_ctrl'])}。

同一评测进程还完成 {b['n']:,} 局双席 BP 自对弈，未结算 {b['discard']} 局。每人每局用药 {b['drug_per_game']:.3f} 次，{pct(b['free_share'])} 的药用于未受控时。未受控且体力严格高于 70% 时用了 {b['counts']['healthy_free_drug']:,} 次，合每人每局 {b['healthy_per_game']:.3f} 次，占全部用药 {pct(b['healthy_share'])}，占该情境行动 {pct(b['healthy_rate'])}。

{option_text(r)}

{context_text(b)}

[梯度曲线](梯度曲线.csv) · [精度曲线](精度曲线.csv) · [历史曲线数据](历史曲线.csv) · [逐只精灵禁选与胜率](阵容曲线.csv)
"""
    for root in ([target,Path(os.environ['RETURN'])] if os.getenv('RETURN') else [target]):
        atomic_text(root/'history.csv',f.getvalue())
        atomic_text(root/'rosters.csv',g.getvalue())
        atomic_text(root/'progress.md',doc)

def context_text(b):
    if not b.get('context'): return '该窗口没有对面携带名单分组。'
    def result(key):
        r=b['context'].get(key)
        if not r: return '未达到两组各 50 次'
        return f"{100*r['median']:.2f} 个百分点（随机中位 {100*r['null_median']:.2f}，P95 {100*r['null_p95']:.2f}）"
    return f"对面十二只名单有无某一成员时，同一精灵的选中率最大差中位数为 {result('pick')}，首发率为 {result('lead')}。每组至少 50 次，按整局置换名单 199 次。"

def option_text(r):
    o=r.get('options')
    c=r['counts']
    lead=f"受控且可使用解控药时，实际使用 {c['cure_ctrl']:,} / {c['cure_available']:,} 次。"
    if not o or not o['covered']: return lead+'该窗口未保存剩余回合与替代动作的分组。'
    tail=f"另有 {o['unclassified']:,} 次未保存分组。" if o['unclassified'] else ''
    return lead+f"""其中 {o['covered']:,} 次有分组，剩 1 回合 {o['eligible_one']:,} 次，剩至少 2 回合 {o['eligible_long']:,} 次。可换人 {o['eligible_swap']:,} 次，可选带解控效果的技能 {o['eligible_skill']:,} 次，两者都有 {o['eligible_both']:,} 次，至少一种 {o['eligible_either']:,} 次。{tail}

**控制至少还剩 2 回合且无其他精灵可换** 时，解控药使用 {o['long_no_swap_cure']:,} / {o['long_no_swap']:,} 次，比例 {pct(o['long_no_swap_rate'])}。其中也没有合法解控技能的，使用 {o['long_stuck_cure']:,} / {o['long_stuck']:,} 次。"""

def additions(r):
    b=r['board']
    c=r['counts']
    o=r.get('options',{})
    yield from (c['cure_ctrl'],c['cure_available'])
    for k in ('covered','unclassified','eligible_one','eligible_long','eligible_swap','eligible_skill','eligible_both',
              'eligible_either','long_no_swap_cure','long_no_swap','long_no_swap_rate','long_stuck_cure','long_stuck'):
        yield o.get(k)
    for k in ('pick','lead'):
        part=b.get('context',{}).get(k) or {}
        for field in ('median','null_median','null_p95'): yield part.get(field)

def by_pet(b,i):
    for k in ('pick','lead'):
        details=(b.get('context',{}).get(k) or {}).get('details',[])
        part=next((r for r in details if r['id']==i),{})
        for field in ('opponent','with_y','with_n','without_y','without_n','signed','gap','null_median','null_p95'):
            yield part.get(field)


def double(r):
    if not r.get('temperatures'): return [None]*12
    a,b=r['temperatures']
    return [a['meds'],a['full_share'],*b['wdl'],b['win_rate'],b['swap'],b['control']['drug_ctrl'],
            b['cap'],b['meds'],b['full_share'],b['discard']]

def low_text(r):
    if not r.get('temperatures'): return '此窗口未记录 0.25。'
    a,b=r['temperatures']
    w,d,l=b['wdl']
    return (f"主指标对第一版第 1409 步，我方温度 **0.25**，{w} 胜、{d} 平、{l} 负，胜率 **{pct(b['win_rate'])}**，"
            f"未结算 {b['discard']} 局。每局主动换人 {b['swap']:.3f} 次，受控用药 {pct(b['control']['drug_ctrl'])}。"
            f"温度 1.0 和 0.25 每局用药分别为 {a['meds']:.3f} 和 {b['meds']:.3f}，"
            f"满血用药占比分别为 {pct(a['full_share'])} 和 {pct(b['full_share'])}。")


def prior_fields(r):
    p=r.get('prior')
    yield (sum(r['wdl'])+r['eval_discard'])//2
    if not p:
        yield from [None]*10
        return
    yield from (p['opponent'],p['age'],*p['wdl'],p['score'],p['lower'],p['upper'],p['pairs'],p['discard'])

def prior_text(r):
    p=r.get('prior')
    if not p: return '一小时前的同路径存档对战缺。'
    w,d,l=p['wdl']
    return (f"对一小时前的自己 {p['opponent']}，实际相隔 {p['age']:.0f} 秒，双方温度 0.25。"
            f"{p['pairs']} 种子双席 {w} 胜、{d} 平、{l} 负，未结算 {p['discard']}。胜加半平得分 **{pct(p['score'])}**，"
            f"按种子配对的 95% 区间 {pct(p['lower'])} 至 {pct(p['upper'])}。")
