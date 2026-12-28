"""把本机对局再脱敏一遍，打成一个 zip。只读 logs/，只写 导出/，不联网。

外壳用 runtime/python.exe -I -X utf8 -Bu app/export.py --logs <日志目录> 调用，
标准输出最后一行是 JSON：done / empty / error。标准输入关掉就停。
"""
import argparse, base64, ctypes, io, json, os, platform, re, secrets, sys, threading, zipfile, zlib
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FORMAT = 1
LIMIT = 20_000_000          # GitHub 附件上限 25 MB（2026-12-27 查官方文档），留余量
MAX_GAME = 100_000_000      # 单局原始日志超过这个就不装，防止吃光内存
LOG_TAIL = 200_000
ISSUE = 'https://github.com/twangrbag/DeepSee-R/issues/new'

# ---- 字段允许清单 ----
# N 数字　S 文字（清洗）　E 固定词　T 时刻秒　D 时刻文字　I 局号　M 刻印编号（形似获得时间）　V 版本串　B 报文正文
def F(n='', s='', e='', **sub):
    return {**dict.fromkeys(n.split(), 'N'), **dict.fromkeys(s.split(), 'S'), **dict.fromkeys(e.split(), 'E'), **sub}

ACT = F('skill_id to_pet_id item_id original_skill_id pet_id not_executed', e='action_type side')
STAT = F('atk def sp_atk sp_def spd acc')
ARRIVAL = F('pet_id hp max_hp xin_hp xin_max', damage_resist=['N'])
SIDE = F('pet_id hp max_hp hp_ratio shield const_shield takeover', stages=STAT, damage_resist=['N'], reserve_hp=['N'],
         buffs=[F('id sp_type source_type source_id num extra', data=['N'])], marks=[F('id source_id num extra')],
         statuses=[F('id turns')], signs=[F('id lv turns sp engine_mark')], imprints=[F('id layers')],
         skills=[F('id pp', effects=['N'])], shown_pp=[F('id pp')], bench_hp=[F('pet_id hp max_hp')],
         visible_buff_ids=['N'], life119=F('spent role reserve'))
TWO = dict(player=SIDE, enemy=SIDE)
IMPACT = F('shield cover status', lv=['N'], buff=[['N']])
TURN = F('turn server_round', e='first', actions=[{**ACT, 'arrival': ARRIVAL}], state=TWO, clicked=ACT,
         replacements=[{**ACT, 'arrival': ARRIVAL}], legal_actions=[ACT], legal_unknown=['S'], source_seq=['N'],
         results=[F('hurt real_hurt heal crit times restraint used priority extra_hurt shield_left', e='side',
                    impact=dict(player=IMPACT, enemy=IMPACT))])
PET = F('pet_id hp max_hp level nature dv initial_max_hp soul_id', ev=['N'], stats=['N'], marks=['M'], resist=['N'],
        effects=[F('item_id status left effect_id', args=['N'])], skills=[F('id')], panel_effects=[['N']])
TEAM = F('team_size title_id', pets=[PET], cloth_ids=['N'])
BATTLE = F('fight_type', e='rule_mode', battle_id='I', started_at='D', players=dict(player=TEAM, enemy=TEAM),
           events=[F('player_pet enemy_pet', e='type')], turns=[TURN], result=F(e='winner'),
           _live=F('round partial', e='trigger', current=TWO, legal_actions=[ACT], legal_unknown=['S'],
                   pending_switches=[ACT], missing=['S']))
SLOT = F('slot catch_time pet_id')
# 大师赛的 room（房间号）故意不收。
RULES = F('mode round left op op_num phase budget target', e='turn_side',
          sides=[F('hand last_op ban_done first', e='side', bans=['N'], picks=['N'], pets=[F('pet_id state cost')])],
          pool=[F('pet_id state', e='owner')])
BP = F('my_starter partial', e='rule_mode phase', session_id='I', my_bag=[SLOT], opponent_pool=[SLOT], my_bans=['N'],
       opp_bans=['N'], my_lineup=['N'], missing=['S'], rules=RULES)
PICK = {**ACT, **F('catch_time confidence remaining', s='label effect')}
ENTRY = F('id ok', s='name text why', e='side kind', value=F('num extra lv turns sp', data=['N']))
DIFF = [F('pet_id engine observed delta', s='field', e='side', candidates=['S'])]
VERSION = F('step games milestone', shape=['N'], **dict.fromkeys(
    'engine_sha256 file sha256 tag model_name model_version dtype ids_sha256 release engine source_sha256'.split(), 'V'))
ADVICE = F('turn win_prob model_ms replay_ms total_ms log_ms simulated', s='notice uncertain status inventoryWarning',
           e='type phase', battle_id='I', top=[PICK], legal=[PICK], selection=[PICK], raw_policy=[PICK],
           grid=[F('pet_id slot catch_time banned', s='label')], notes=['S'], gear=['S'], wear=['S'], hints=['S'],
           unscored=[ENTRY], excluded=[{**ACT, **F(s='reason action')}], draft_board=['N'],
           curve=[F('turn win_prob', down=['S'])], version=VERSION)
OBSERVED = F('recognized skill red col crit resist shield cover absorb prior before possible after best', s='status', e='side',
             **{k: ['N'] for k in 'ref power levels separate q0 range rolled q'.split()}, risk=['S'], support=['N'])
ADVISOR = {**ADVICE, **F('server_round lead lost', s='reason labels clicked_label replaced baseline', e='kind winner',
           utc='D', own=['N'], other=['N'], skills=[['N']], panels={'#': 'S'}, remaining={'#': 'N'}, state=TWO, swap=ACT,
           clicked=ACT, entries=[ENTRY], diff=DIFF, observed=TWO, predicted=TWO, observations=[('J', OBSERVED)],
           panel123=F('count pet_id', s='source', estimate=['N']),
           events=[F('actor amount damage_kind delta fsm skill stat target', e='kind')])}
SEQ = F('seq')
FILES = {
    'bp': F(e='type', source=SEQ, bp=BP),
    'snapshots': F(e='type', ts='T', source=SEQ, battle=BATTLE),
    'packets': F('seq cmd server_seq bytes body_kept masked', e='direction', ts='T', body='B'),
    'unknown': F('seq cmd bytes masked at', s='reason', e='direction', ts='T', body='B'),
    'advice': F(ts='T', line=('J', ADVICE)),
    # actions 在 settle 里分双方，在 public_turn 里是列表。
    'advisor': {**ADVISOR, 'actions': ('任一', [ACT], dict.fromkeys(('player', 'enemy'), {**ACT, 'arrival': ARRIVAL}))},
}
# E 类字段只收这些词。没见过的词不放，字段名记进说明。
WORDS = set('''player enemy both draw skill switch item pass ban starter lineup fight replace sports other wild unknown 3v3
expert cost battle_begin battle_snapshot bp_snapshot source_lost turn_end decision battle_end battle_start s2c c2s
advice settle scene correction start stop gap end receipt public_turn replacement candidates buffs signs statuses marks
stage damage heal enter stages engine_signs turns'''.split())
def _names(t):
    if isinstance(t, dict):
        for k, v in t.items():
            yield k
            yield from _names(v)
    elif isinstance(t, (list, tuple)):
        for v in t: yield from _names(v)
NAMES = {k for k in _names(FILES) if k != '#'}
WORDS |= NAMES

# ---- 文字里的个人信息 ----
_REST = r'[^"\'<>|*?\r\n]*'
FOUND = [
    ('邮箱', re.compile(r'[\w.+-]+@[\w-]+(?:\.[\w-]+)+')),
    ('网络路径', re.compile(r'\\\\[^\s\\"\'<>|]+\\' + _REST)),
    ('盘符路径', re.compile(r'(?<![A-Za-z])[A-Za-z]:[\\/]' + _REST)),
    ('本机路径', re.compile(r'(?<![\w<>])/(?:home|Users|mnt|root)/' + _REST)),
    ('昵称或账号', re.compile(r'(?i)(?:昵称|米米号|账号|密码|nick_?name|nick|user_?name|user_?id|uid|uin|account|token|login)["\']?\s*[:=：]\s*[^\s,，;；}]+')),
    ('日期或时刻', re.compile(r'\d{4}(?:-|/|年)\d{1,2}(?:-|/|月)\d{1,2}日?(?:[T ]?\d{1,2}:\d\d(?::\d\d(?:\.\d+)?)?)?(?:Z|[+-]\d\d:?\d\d)?')),
    ('日期或时刻', re.compile(r'(?<![\d:])\d{1,2}:\d\d:\d\d(?:\.\d+)?(?![\d:])')),
    ('网卡地址', re.compile(r'(?i)(?<![\w:-])(?:[0-9a-f]{2}[:-]){5}[0-9a-f]{2}(?![\w:-])')),
    ('IP', re.compile(r'(?<![\d.])(?:(?:25[0-5]|2[0-4]\d|1?\d?\d)\.){3}(?:25[0-5]|2[0-4]\d|1?\d?\d)(?![\d.])')),
    ('IP', re.compile(r'(?<![\w:])(?:[0-9a-fA-F]{0,4}:){2,7}[0-9a-fA-F]{0,4}(?![\w:])')),
    ('用户标识', re.compile(r'S-1-5-21-[\d-]+')),
]
LONG = re.compile(r'\d{7,}')
_VERSION = re.compile(r'[\w.\- ·]{1,96}')

def personal():
    """这台电脑上的用户名、电脑名。取不到的不猜。"""
    e = os.environ
    got = {'用户名': [e.get('USERNAME'), e.get('USER'), Path(e['USERPROFILE']).name if e.get('USERPROFILE') else None],
           '电脑名': [e.get('COMPUTERNAME'), e.get('USERDOMAIN'), platform.node().split('.')[0]]}
    if os.name == 'nt':
        n = ctypes.c_ulong(256); b = ctypes.create_unicode_buffer(256)
        if ctypes.windll.secur32.GetUserNameExW(3, b, ctypes.byref(n)): got['用户名'].append(b.value)      # 显示名，常是真名
    return [(kind, w) for kind, ws in got.items() for w in sorted({w.strip() for w in ws if w and w.strip()}, key=len, reverse=True)]

def word_rule(w):
    return re.compile(r'(?<![A-Za-z0-9])' + re.escape(w) + r'(?![A-Za-z0-9])' if w.isascii() else re.escape(w), re.I)

def known_word(s):
    """全由字段名、固定词和短数字拼成的标识，例如 turns[3].player.stages。"""
    return all(w in WORDS or w.isdigit() and len(w) < 7 for w in re.split(r'[.\[\]]+', s) if w)


class Stop(Exception): pass
class Refuse(Exception): pass
DROP = object()


# ---- 报文正文：布局照录制器 Messages.cs，只为找到要抹的字节 ----
class Body:
    """抹掉昵称、跳过段、没名字的大数，席位只留 0/1/2/9，刻印编号重编。读不懂就抛 ValueError。"""
    def __init__(self, raw, marks=None):
        self.b, self.p, self.marks, self.changed = bytearray(raw), 0, marks, False
    def need(self, n):
        if n < 0 or len(self.b) - self.p < n: raise ValueError('正文长度')
    def get(self): self.need(4); return int.from_bytes(self.b[self.p:self.p + 4], 'big')
    def put(self, v):
        v = v.to_bytes(4, 'big')
        if self.b[self.p:self.p + 4] != v: self.b[self.p:self.p + 4] = v; self.changed = True
        self.p += 4
    def i(self): v = self.get(); self.p += 4; return v
    def n(self, k): self.need(4 * k); self.p += 4 * k
    def u8(self): self.need(1); self.p += 1; return self.b[self.p - 1]
    def h(self): self.need(2); self.p += 2; return int.from_bytes(self.b[self.p - 2:self.p], 'big')
    def zero(self, n):
        self.need(n)
        if any(self.b[self.p:self.p + n]): self.b[self.p:self.p + n] = bytes(n); self.changed = True
        self.p += n
    def x(self): self.zero(4)                                   # 录制器也不知道含义的数，一律清零
    def uid(self): v = self.get(); self.put(v if v in (0, 1, 2, 9) else 9)
    def catch(self): v = self.get(); self.put(v if v < 1000 else 999)
    def mark(self):
        v = self.get()
        if self.marks is not None: v = v and self.marks.setdefault(v, len(self.marks) + 1)
        elif v > 100_000: self.changed = True
        self.put(v)
    def count(self, each):
        n = self.i()
        if n > 4096 or n * each > len(self.b) - self.p: raise ValueError('条数')
        return n
    def ints(self): self.n(self.count(4))
    def imprints(self): n = self.u8(); self.need(3 * n); self.p += 3 * n
    def signs(self): self.n(2 * self.count(8))
    def fields(self): self.need(6); self.p += 6
    def hps(self):
        for _ in range(self.count(25)): self.catch(); self.n(5); self.imprints()
    def pet(self):
        self.n(1); self.zero(16); self.n(4); self.zero(12); self.n(13); self.x(); self.n(10); self.catch(); self.zero(12)
        for _ in range(3): self.mark()
        n = self.h(); self.need(24 * n); self.p += 24 * n
        self.n(15); self.zero(88); self.n(3)
    def ready(self):
        mode = self.i(); self.n(1)
        for _ in range(2):
            self.uid(); self.zero(16); self.x(); self.zero(8 * self.count(8))
            for _ in range(self.count(200)): self.pet()
            for _ in range(self.count(8)): self.n(1); self.x()
            self.n(1)
        if mode in (9, 40) and len(self.b) - self.p == 24: del self.b[self.p:]; self.changed = True
    def start(self):
        self.n(2)
        for _ in range(2):
            self.uid(); self.n(1); self.zero(16); self.catch(); self.n(3); self.x(); self.n(15); self.hps(); self.catch()
            self.n(3); self.x(); self.ints(); self.zero(12); self.fields(); self.imprints(); self.signs(); self.n(11)
    def attack(self):
        self.uid(); self.n(2); self.catch(); self.n(9); self.n(2 * self.count(8)); self.n(1)
        n = self.u8(); self.need(n); self.p += n
        self.ints(); self.n(3 * self.count(12)); self.n(3); self.ints(); self.hps(); self.catch(); self.n(2); self.x()
        self.ints(); self.fields(); self.imprints(); self.signs(); self.n(5); self.ints(); self.n(11); self.catch()
    def use(self): self.attack(); self.attack()
    def change(self):
        self.uid(); self.n(1); self.catch(); self.zero(16); self.n(3); self.n(2 * self.count(8)); self.n(15); self.hps()
        self.n(3); self.ints(); self.zero(24); self.fields(); self.imprints(); self.signs(); self.n(5); self.x(); self.n(6)
    def item(self): self.uid(); self.n(4)
    def over(self): self.u8(); self.n(1); self.uid(); self.zero(44); self.n(1)
    def stage(self):
        self.n(1); n = self.count(60)
        if n > 14: raise ValueError('阶段数')
        for _ in range(n):
            self.n(1)
            for _ in range(2):
                self.uid(); self.catch(); self.n(2)
                m = self.count(1); self.need(m); self.p += m
                self.n(3 * self.count(12))
                for _ in range(2):
                    for _ in range(self.count(32)): self.n(7); self.ints()
                self.zero(8 * self.count(8))
    def picks(self, n):
        for _ in range(n): self.catch()
    def expert(self):
        self.n(1)
        for _ in range(2): self.uid(); self.n(19)
        self.uid(); self.n(4)
        for _ in range(self.count(12)):
            self.n(1); v = self.get(); self.put(v if v in (0, 1, 2, 9, 100) else 9); self.n(1)
    def cost(self, query=False):
        if query: self.x()
        self.n(1); self.zero(4); self.n(4)                      # 第二个是房间号
        for _ in range(2): self.uid(); self.zero(16); self.n(37); self.n(1); self.n(12); self.x(); self.n(1); self.n(1); self.n(6); self.x(); self.n(1)
    def run(self, cmd, up):
        f = {(2405, 1): lambda: self.n(1), (2406, 1): lambda: (self.catch(), self.n(1), self.x()), (2406, 0): self.item,
             (2407, 1): self.catch, (2407, 0): self.change, (2503, 0): self.ready, (2504, 0): self.start, (11012, 0): self.start,
             (2505, 0): self.use, (2506, 0): self.over, (2595, 0): self.stage, (45137, 1): lambda: self.n(2),
             (45139, 1): lambda: self.n(3), (45139, 0): self.uid, (45141, 0): lambda: (self.n(1), self.uid(), self.n(1)),
             (45140, 0): lambda: (self.n(1), self.uid(), self.n(1)), (45143, 0): lambda: (self.x(), self.picks(3)),
             (45144, 1): lambda: (self.n(2), self.uid(), self.picks(5)), (42282, 0): lambda: (self.x(), self.x(), self.picks(1)),
             (42283, 0): lambda: (self.x(), self.x(), self.picks(5)), (42284, 0): lambda: (self.x(), self.x(), self.picks(3)),
             (41478, 0): self.expert, (41480, 0): self.expert, (47718, 0): self.cost, (47720, 0): self.cost,
             (47721, 0): lambda: self.cost(True), (41479, 1): lambda: self.n(3), (47719, 1): lambda: self.n(2)}.get((cmd, int(up)))
        if f is None: raise ValueError('没登记的命令')
        f()
        if self.p != len(self.b): raise ValueError('多出来的尾巴')
        return bytes(self.b)


def stamp(s):
    m = re.fullmatch(r'(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d)(\.\d+)?(Z|[+-]\d\d:\d\d)', s)
    if not m: raise ValueError('时间写法')
    return datetime.fromisoformat(m[1] + '+00:00' if m[3] == 'Z' else m[1] + m[3]).timestamp() + float(m[2] or 0)


# ---- 清洗 ----
class Cleaner:
    def __init__(self, ids, words):
        self.ids = ids                                          # 本机见过的全部局号（字符串）
        self.words = [(kind, word_rule(w)) for kind, w in words]
        self.root = re.compile('[\\\\/]'.join(map(re.escape, re.split(r'[\\/]+', str(ROOT)))), re.I)
        self.memo, self.unknown, self.dropped, self.bad = {}, {}, 0, 0
    def begin(self, old, new, t0):
        self.old, self.new, self.t0, self.marks, self.file = str(old), new, t0, {}, ''
        self.memo.clear(); self.turns = ([], [])
    def note(self, path, why=''):
        name = path.rsplit('.', 1)[-1]
        if not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]{0,40}', name) or self.text(name) != name: path = path[:-len(name)] + '（名字不规范）'
        self.unknown.setdefault(self.file, set()).add(path.lstrip('.') + why)
        return DROP
    def text(self, s):
        got = self.memo.get(s)
        if got is None: got = self.memo[s] = s if known_word(s) else self._text(s)
        return got
    def _text(self, s):
        s = self.root.sub('<包>', s)
        for kind, rule in FOUND: s = rule.sub('<' + kind + '>', s)
        for kind, rule in self.words: s = rule.sub('<' + kind + '>', s)
        return LONG.sub(lambda m: str(self.new) if m[0].lstrip('0') == self.old else '<长数字>', s)
    def value(self, v, t, path=''):
        if t.__class__ is dict:
            if v.__class__ is not dict: return self.note(path, '（类型不符）')
            out = {}
            for k, x in v.items():
                y = t.get(k)
                if y is None and k.isdigit() and len(k) < 7: y = t.get('#')
                if y is None: self.note(path + '.' + k); continue
                if x is None: out[k] = None; continue
                if y == 'N' and (x.__class__ is int and -1_000_000 < x < 1_000_000 or x.__class__ is bool): out[k] = x; continue
                x = self.turnlist(x, path) if k == 'turns' and y.__class__ is list and y[0] is TURN else self.value(x, y, path + '.' + k)
                if x is not DROP: out[k] = x
            return out
        if t.__class__ is list:
            if v.__class__ is not list: return self.note(path, '（类型不符）')
            t = t[0]
            if t == 'N' and all(x.__class__ is int and -1_000_000 < x < 1_000_000 for x in v): return v
            out = [None if x is None else self.value(x, t, path) for x in v]
            return [None if x is DROP else x for x in out]
        if t.__class__ is tuple:
            if t[0] == '任一': return self.value(v, next((x for x in t[1:] if x.__class__ is v.__class__), t[1]), path)
            if v.__class__ is str and v[:1] == '{':             # JSON 套在字符串里
                try: inner = json.loads(v)
                except ValueError: return self.note(path, '（读不懂）')
                return json.dumps(self.value(inner, t[1], path), ensure_ascii=False, separators=(',', ':'))
            t = 'S'
        if t == 'N':
            if v.__class__ is bool: return v
            if v.__class__ is int:
                if len(self.old) >= 7 and str(v) == self.old: return self.new
                if str(v) in self.ids and abs(v) >= 1_000_000: return self.note(path, '（别局局号）')
                if 1_500_000_000 < v < 2_100_000_000 or 1_500_000_000_000 < v < 2_100_000_000_000: return self.note(path, '（像时刻）')
                return v
            return v if v.__class__ is float and not 1.5e9 < v < 2.1e9 else self.note(path, '（类型不符）')
        if t == 'T': return self.since(v, path) if v.__class__ in (int, float) else self.note(path, '（类型不符）')
        if t == 'I': return self.new if str(v) == self.old else self.note(path, '（局号对不上）')
        if t == 'M': return v and self.marks.setdefault(v, len(self.marks) + 1) if v.__class__ is int else self.note(path, '（类型不符）')
        if v.__class__ is not str: return self.note(path, '（类型不符）')
        if t == 'S': return self.text(v)
        if t == 'E': return v if v in WORDS else self.note(path, '（没见过的取值）')
        if t == 'V': return v if _VERSION.fullmatch(v) and not any(r.search(v) for _, r in self.words) else self.note(path, '（写法不符）')
        if t == 'D':
            try: return self.since(stamp(v), path)
            except ValueError: return self.note(path, '（写法不符）')
        raise AssertionError(t)
    def since(self, v, path):
        s = round(v - self.t0, 3)
        return s if abs(s) < 1.5e9 else self.note(path, '（时刻不对）')     # 差出几十年，还看得出日期
    def turnlist(self, v, path):
        """快照是累计的，前面各回合几乎不变，直接用上一帧的结果。"""
        if v.__class__ is not list: return self.note(path + '.turns', '（类型不符）')
        old, new = self.turns
        out = [new[i] if i < len(old) and old[i] == x else self.value(x, TURN, path + '.turns') for i, x in enumerate(v)]
        self.turns = (v, out)
        return [None if x is DROP else x for x in out]
    def line(self, file, d):
        self.file = file
        body = d.get('body') if file in ('packets', 'unknown') and d.__class__ is dict else None
        if body is not None:
            d = dict(d); del d['body']
        d = self.value(d, FILES[file])
        if d is DROP: raise ValueError('不是对象')
        if body == '': d['body'] = ''
        elif body is not None:
            try: d['body'] = base64.b64encode(Body(base64.b64decode(body, validate=True), self.marks).run(d.get('cmd'), d.get('direction') == 'c2s')).decode()
            except (ValueError, TypeError): d['body_kept'] = False; self.dropped += 1
        return d


# ---- 一局 ----
def rows(path, bad=None):
    """逐行读。最后一行没有换行符，说明还在写，不要。"""
    try: f = path.open('rb')
    except FileNotFoundError: return
    with f:
        for raw in f:
            if raw[-1:] != b'\n' and bad: bad(); return
            if not raw.strip(): continue
            try: yield json.loads(raw)
            except ValueError:
                if bad: bad()

def began(folder):
    """这局最早的时刻。各文件只看第一条能读的。"""
    got = []
    for name, pick in (('packets', lambda d: d['ts']), ('unknown', lambda d: d['ts']), ('advice', lambda d: d['ts']),
                       ('advisor', lambda d: stamp(d['utc'])), ('snapshots', lambda d: stamp(d['battle']['started_at']))):
        for d in rows(folder / (name + '.jsonl')):
            try: got.append(float(pick(d)))
            except (KeyError, TypeError, ValueError): pass
            break
    return min(got) if got else None

def game(folder, clean, new, t0, stop):
    """返回 [(文件名, 字节)]、结果、回合数。没有对战快照就不算一局。"""
    clean.begin(folder.name, new, t0)
    def bad(): clean.bad += 1
    out, winner, turns, seen = [], None, 0, False
    for file in FILES:
        buf = io.BytesIO()
        for d in rows(folder / (file + '.jsonl'), bad):
            if stop.is_set(): raise Stop
            try: d = clean.line(file, d)
            except (ValueError, AttributeError): bad(); continue
            if file == 'snapshots' and 'battle' in d:
                seen = True; turns = len(d['battle'].get('turns') or ()); winner = (d['battle'].get('result') or {}).get('winner')
            buf.write(json.dumps(d, ensure_ascii=False, separators=(',', ':')).encode() + b'\n')
        if buf.tell(): out.append((file + '.jsonl', buf.getvalue()))
    if not seen: return None
    try: d = json.loads((folder / f'battle_{folder.name}.json').read_bytes())
    except FileNotFoundError: pass
    except ValueError: bad()
    else:
        clean.file = 'battle'
        d = clean.value(d, BATTLE)
        if d is not DROP: out.append((f'battle_{new}.json', json.dumps(d, ensure_ascii=False, separators=(',', ':')).encode()))
    return out, {'player': '胜', 'enemy': '负', 'draw': '平'}.get(winner, '中途断开'), turns

def startup(path, clean):
    """启动日志：行首时刻改成离本文件第一条的秒数，其余按文字清洗。"""
    try: raw = path.read_bytes()
    except FileNotFoundError: return None
    if len(raw) > LOG_TAIL: raw = raw[-LOG_TAIL:].split(b'\n', 1)[-1]
    first, out = None, []
    for s in raw.decode('utf-8', 'replace').splitlines():
        m = re.match(r'(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d) ', s)
        head = ''
        if m:
            try: at = datetime.fromisoformat(m[1])
            except ValueError: at = None
            if at:
                first = first or at
                head = f'+{int((at - first).total_seconds())}秒 '
            s = s[m.end():]
        out.append(head + clean._text(s))
    return ('\n'.join(out) + '\n').encode() if out else None


# ---- 自查：从写好的 zip 重新读，不信前面的清洗 ----
TOKEN = re.compile(r'"((?:[^"\\]|\\.)*)"(\s*:)?')
NUMBER = re.compile(r'(?<![\w.])\d{7,}(?!\w)')
BODY = re.compile(r'"body":"([^"]*)"')

def look(s, words, ids):
    if known_word(s): return None
    for kind, rule in FOUND:
        if rule.search(s): return kind
    for kind, rule in words:
        if rule.search(s): return kind
    if any(m.lstrip('0') in ids for m in LONG.findall(s)): return '未改的局号'

def inspect(path, words=(), ids=()):
    """返回 (哪一项, 哪个文件)，干净就返回 None。收包脚本也用它。"""
    words, ids = [(k, word_rule(w)) for k, w in words], {i for i in ids if len(i) >= 7}
    def structured(text, extra=()):
        for s, key in set(TOKEN.findall(text)):
            s = json.loads('"' + s + '"')
            if key:
                if s not in NAMES and s not in extra and not (s.isdigit() and len(s) < 7):
                    return '昵称字段' if re.search(r'(?i)nick|name|user|uid|uin|account|昵称|米米号', s) else '没见过的字段'
            elif s[:1] == '{':
                got = structured(s)
                if got: return got
            elif not (_HASH.fullmatch(s) or s in extra) and (got := look(s, words, ids)): return got
        for s in set(NUMBER.findall(text)):
            if s in ids: return '未改的局号'
            if 1.5e9 < int(s) < 2.1e9 or 1.5e12 < int(s) < 2.1e12: return '日期或时刻'
    with zipfile.ZipFile(path) as z:
        for info in z.infolist():
            name = info.filename
            got = look(name, words, ids)
            if got: return got, '文件名'
            text = z.read(info).decode('utf-8')
            if name == '请先看.txt': continue                   # 固定文案
            if name == '说明.json':
                d = json.loads(text)
                got = next((g for g in (look(str(s), words, ids) for part in (d['没放的字段'],) for v in part.values() for s in v) if g), None)
            elif name.endswith('.log'):
                got = next((g for g in (look(s, words, ids) for s in text.splitlines()) if g), None)
            else:
                if name.endswith(('packets.jsonl', 'unknown.jsonl')):
                    for line in text.splitlines():
                        d = json.loads(line)
                        if not d.get('body'): continue
                        b = Body(base64.b64decode(d['body']))
                        try: b.run(d['cmd'], d['direction'] == 'c2s')
                        except ValueError: return '读不懂的报文', name
                        if b.changed: return '报文里的昵称或编号', name
                    text = BODY.sub('"body":""', text)
                got = structured(text)
            if got: return got, name
_HASH = re.compile(r'[0-9a-f]{64}')


# ---- 说明 ----
def capture():
    """录制器不留收包方式的记录。这里照它的判断（Tap.HasMonitor）看同一组接口在不在。"""
    if os.name != 'nt': return '没查到（不是 Windows）'
    try: dll = ctypes.WinDLL(str(Path(os.environ['SystemRoot']) / 'System32/PktMonApi.dll'))
    except (OSError, KeyError): return '备用 NDIS（按本机接口推断，缺 PktMonApi）'
    need = '''Initialize Uninitialize CreateLiveSession CloseSessionHandle SetSessionActive EnumDataSources AddSingleDataSourceToSession
              AddCaptureConstraint CreateRealtimeStream CloseRealtimeStream AttachOutputToSession'''.split()
    lost = [n for n in need if not hasattr(dll, 'PacketMonitor' + n)]
    return '备用 NDIS（按本机接口推断，缺 ' + lost[0] + '）' if lost else 'PktMonApi（按本机接口推断）'

def windows():
    if os.name != 'nt': return platform.platform()
    import winreg
    v = sys.getwindowsversion()
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SOFTWARE\Microsoft\Windows NT\CurrentVersion') as k:
        try: patch = '.' + str(winreg.QueryValueEx(k, 'UBR')[0])
        except FileNotFoundError: patch = ''
    return f'{v.major}.{v.minor}.{v.build}{patch}'

def release():
    name = (ROOT / 'active').read_text(encoding='utf-8-sig').strip()
    return json.loads((ROOT / name / 'g4-45.json').read_text(encoding='utf-8'))

README = '''这个压缩包里有什么
  {n} 局对局的日志：选人、每回合局面、战斗报文、小窗给过的建议和复盘结算。
  说明.json：包版本、模型名、引擎标识、Windows 版本号、收包方式、每局胜负和回合数。
  两份启动日志，已清洗。

已经去掉了什么
  米米号、昵称、Windows 用户名、电脑名、本机路径、IP。
  局号换成了 1、2、3 这样的编号。日期和时刻换成了从该局开始算起的秒数。
  不认识的字段一律没放，只在 说明.json 里记了字段名。
  双方的精灵、技能、套装、称号和每回合操作还在，没有这些就看不出规则对不对。

发给谁由你决定
  小窗不会自动上传，这个文件现在只在你的电脑里。不想发，直接删掉就行。

怎么发
  1. 打开 {url}
  2. 把这个 zip 拖进输入框，等它传完，再提交。
  注意：GitHub 上所有人都能看到、都能下载。

发来就表示你同意我们用它改进模型和规则。
'''


# ---- 打包 ----
def pack(logs, out, limit=LIMIT, words=None, stop=None):
    stop = stop or threading.Event()
    words = personal() if words is None else words
    meta = release()
    folders = [p for p in (logs.iterdir() if logs.is_dir() else ()) if p.name.isdigit() and p.is_dir()]
    ids = {p.name for p in folders}
    clean = Cleaner(ids, words)
    clean.begin(0, 0, 0)
    played, undated = [], 0
    for p in folders:
        shot = p / 'snapshots.jsonl'
        if not shot.is_file() or not shot.stat().st_size: continue      # 只选了人、没开打
        t0 = began(p)
        if t0 is None: undated += 1
        else: played.append((t0, p))
    played.sort(key=lambda x: x[0], reverse=True)
    if not played and not undated: return dict(type='empty')
    out.mkdir(exist_ok=True)
    for old in out.glob('.打包中-*.tmp'): old.unlink()                  # 上次没做完留下的
    code = ''.join(secrets.choice('abcdefghjkmnpqrstuvwxyz23456789') for _ in range(6))
    tmp = out / f'.打包中-{code}.tmp'
    info = {'格式': FORMAT, '包版本': meta['model_version'], '模型名': meta['model_name'], '引擎标识': meta['engine_sha256'],
            '存档摘要': meta['sha256'], 'Windows 版本号': windows(), '收包方式': capture(), '对局': []}
    def entry(z, name, data):
        e = zipfile.ZipInfo(name)                                       # 固定 1980 年，不带打包时刻
        e.compress_type = zipfile.ZIP_DEFLATED; e.external_attr = 0o644 << 16
        z.writestr(e, data, compresslevel=6)
    used, full, big, unread = 60_000, False, 0, undated                 # 先给说明和文件目录留 60 KB
    try:
        with zipfile.ZipFile(tmp, 'x') as z:
            for name in ('startup.log', 'recorder-startup.log'):
                data = next((d for d in (startup(p / name, clean) for p in dict.fromkeys((ROOT / 'logs', logs))) if d), None)
                if data: entry(z, '启动日志/' + name, data); used += len(zlib.compress(data, 6)) + 300
            for t0, p in played:
                if stop.is_set(): raise Stop
                if sum(f.stat().st_size for f in p.glob('*.json*')) > MAX_GAME: big += 1; continue
                got = game(p, clean, len(info['对局']) + 1, t0, stop)
                if got is None: unread += 1; continue
                files, result, turns = got
                size = sum(len(zlib.compress(b, 6)) + 300 for _, b in files)
                if used + size > limit: full = True; break
                n = len(info['对局']) + 1
                for name, data in files: entry(z, f'对局/{n}/{name}', data)
                used += size
                info['对局'].append({'编号': n, '结果': result, '回合数': turns})
            if not info['对局']:
                raise Refuse('最近一局太大，装不下' if full or big else '对局日志读不出来')
            info.update({'局数': len(info['对局']), '只装了最近的': full, '太大没装': big, '读不出没装': unread,
                         '没读懂的行': clean.bad, '没放的报文正文': clean.dropped,
                         '没放的字段': {k: sorted(v) for k, v in sorted(clean.unknown.items())},
                         '注': '局号已换。引擎拿局号当随机种子，重放得到的概率会和当时略有出入；当时给出的建议在各局 advice.jsonl。'})
            entry(z, '说明.json', json.dumps(info, ensure_ascii=False, indent=1).encode())
            entry(z, '请先看.txt', b'\xef\xbb\xbf' + README.format(n=len(info['对局']), url=ISSUE).replace('\n', '\r\n').encode())
        found = inspect(tmp, words, ids)
        if found: raise Refuse(f'自查发现还有{found[0]}，没有生成', f'自查没过：{found[0]}，在 {found[1]}')
        if tmp.stat().st_size > limit: raise Refuse('压缩包超过大小上限，没有生成')
        model = re.sub(r'[^\w]', '', re.split(r'[-\s]', meta['model_name'])[-1])
        dest = out / f'DeepSee-R-对局-{model}-{len(info["对局"])}局-{code}.zip'
        tmp.rename(dest)
    finally:
        tmp.unlink(missing_ok=True)
    return dict(type='done', games=len(info['对局']), partial=full, file=str(dest), bytes=dest.stat().st_size)

def main():
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument('--logs', type=Path, default=ROOT / 'logs')
    a.add_argument('--out', type=Path, default=ROOT / '导出')
    a.add_argument('--watch', action='store_true', help='标准输入关掉就停，给外壳用')
    a = a.parse_args()
    stop = threading.Event()
    if a.watch: threading.Thread(target=lambda: (sys.stdin.buffer.read(), stop.set()), daemon=True).start()
    try: r = pack(a.logs, a.out, stop=stop)
    except Stop: r = dict(type='error', text='已取消', detail='小窗关了')
    except Refuse as e: r = dict(type='error', text=e.args[0], detail=e.args[-1])
    except Exception as e:
        import traceback
        text = ('磁盘空间不够，没有导出' if getattr(e, 'errno', 0) == 28 or getattr(e, 'winerror', 0) in (39, 112) else
                '导出目录写不进去，换个解压位置' if isinstance(e, PermissionError) else '打包出错，请看 logs/startup.log')
        r = dict(type='error', text=text, detail=traceback.format_exc())
    print(json.dumps(r, ensure_ascii=False), flush=True)
    sys.stdout.flush()
    os._exit(0)                                                 # 看着标准输入的线程不拦退出

if __name__ == '__main__': main()
