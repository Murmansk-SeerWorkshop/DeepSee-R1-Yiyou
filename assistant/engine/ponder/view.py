import json
import re
import sqlite3
from pathlib import Path
from functools import lru_cache
import numpy as np
from paths import ENGINE
from schema21 import BOARD, KNOWN, LIMIT, ROWS, WIDTH, UNKNOWN_MOVE

def enum(path, name):
    text = re.sub('//[^\\n]*|/\\*.*?\\*/', '', path.read_text(), flags=re.S)
    body = re.search('enum (?:class )?' + name + '\\s*\\{([^}]+)', text)[1]
    out = {}
    v = -1
    for field in body.split(','):
        if field.strip():
            key, sep, value = field.partition('=')
            v = int(value.strip()) if sep else v + 1
            out[key.strip()] = v
    return out

def combine(cells):
    mean = sum(cells) / len(cells)
    if len(cells) > 1:
        if min(cells) >= 2:
            return mean * 2
        if min(cells) == 0:
            return mean / 2
    return mean

def stage(level):
    return (2 + max(level, 0)) / (2 + max(-level, 0))

class Public:

    def __init__(self, pool):
        self.pool = {p['id']: p['variants'] for p in pool.cfg['pets']}
        rule = ENGINE / 'include/effects/rule_center.h'
        self.rule = enum(rule, 'RuleCategory')
        self.seal = enum(rule, 'SealKind')
        self.kind = enum(Path(__file__).with_name('public21.h'), 'Kind')
        path = ENGINE / 'scripts/data/processed/seer_unity.sqlite'
        import buffs85
        self.buffs = buffs85
        with sqlite3.connect(path.as_uri() + '?mode=ro', uri=True) as db:
            self.pets = {i: (name, (a, b), atk, spa) for i, name, a, b, atk, spa in db.execute('select id,name,type,type2,atk,sp_atk from monsters')}
            self.skills = {i: tuple(info) for i, *info in db.execute('select id,name,type_id,category,power,priority from moves')}
            self.elements = {i: tuple(json.loads(s)) for i, s in db.execute('select id,en from skill_types where en is not null')}
            self.cells = {(a, b): v for a, b, v in db.execute('select attacker_type,defender_type,multiple from types_relation')}
            self.meta = self.buffs.catalog(db)

    @lru_cache(None)
    def types(self, ids):
        return tuple(dict.fromkeys((t for i in ids if i in self.elements for t in self.elements[i] if t)))

    @lru_cache(None)
    def rate(self, atk, defence):
        a, b = (self.types(atk), self.types(defence))
        if not a or not b:
            return 1.0
        mult = [combine([self.cells.get((i, j), 1.0) for i in a]) for j in b]
        return combine(mult) if len(a) == 1 else sum(mult) / len(mult)

    def limits(self, x, state):
        if state is not None:
            return self.buffs.restrictions(dict(player=state['enemy'], enemy=state['player']))[1]
        block = set()
        if any((x[77 + i] for i in self.buffs.CONTROL)):
            block.add('stuck')
        for row in x[ROWS:ROWS + WIDTH * LIMIT].reshape(LIMIT, WIDTH):
            if row[0] != self.kind['Seal'] or row[3] != 1 or row[8] or int(row[13]) & (8 | 16):
                continue
            cat, detail = (row[7], row[6])
            if cat == self.rule['SKILL_BAN']:
                block.add('attr')
            if cat == self.rule['SWITCH_LOCK']:
                block.add('switch')
            if cat == self.rule['ATTACK_NULLIFY']:
                block.add('attack')
            if cat == self.rule['SEAL']:
                if detail in (self.seal['SEAL_ATTACK'], self.seal['SEAL_ALL']):
                    block.add('attack')
                if detail in (self.seal['SEAL_ATTRIBUTE'], self.seal['SEAL_ALL']):
                    block.add('attr')
        return block

    def candidates(self, pid, shown):
        variants = self.pool.get(pid)
        if not variants:
            return shown[-5:]
        best = max(variants, key=lambda v: (len(set(v['skills']) & set(shown)), v['weight']))
        base = list(dict.fromkeys(best['skills']))
        for m in shown:
            if m not in base:
                unshown = [i for i, v in enumerate(base) if v not in shown]
                if not unshown:
                    return shown[-5:]
                i = next((i for i in reversed(unshown) if i != 4), unshown[-1])
                base[i] = m
        return base

    def read(self, x, state=None, board=None):
        slot = round(float(x[3]) * 5)
        own = x[128 + 144 * slot:128 + 144 * (slot + 1)]
        me = round(float(own[0]) * 5000)
        pid = round(float(x[9]) * 5000)
        enemy = None if state is None else state['enemy']
        if state is not None:
            me = state['player']['pet_id']
            pid = enemy['pet_id']
        mine = tuple(np.rint(own[1:3] * 150).astype(int))
        foe = tuple(np.rint(x[10:12] * 150).astype(int))
        ids = list(map(int, board if board is not None else x[BOARD:BOARD + 19]))
        bans, bag = (ids[4:7], ids[7:19])
        hist = x[1088:1376].reshape(6, 48)
        hp = {round(float(r[0]) * 5000): float(r[4]) for r in hist if r[0] > 0}
        visible = [round(float(m) * 40000) for m in x[992:1088:8] if m > 0]
        visible = [m for m in visible if m != UNKNOWN_MOVE]
        spent = {}
        for j, r in enumerate(hist):
            if r[3]:
                counts = x[KNOWN + j * 55 + 49:KNOWN + j * 55 + 54]
                spent = {round(float(m) * 40000): int(n) for m, n in zip(r[8::8], counts) if m}
        pp = {}
        if enemy is not None:
            for h in enemy.get('shown_pp', []):
                pp.setdefault(h['id'], set()).add(h['pp'])
        shown = list(dict.fromkeys(visible + list(pp)))
        block = self.limits(x, state)
        moves = self.candidates(pid, shown)
        denied, damage, mf = ({}, {}, [])
        for m in moves:
            if m not in self.skills:
                raise ValueError(('公开技能缺官库资料', m))
            name, typ, cat, power, priority = self.skills[m]
            attr = cat == 4
            if pp.get(m) == {0}:
                denied[m] = 'PP'
            elif m in self.meta:
                _, pierce, force, compensate = self.meta[m]
                if not force and (not compensate):
                    if attr and 'attr' in block:
                        denied[m] = '封属'
                    elif cat in (1, 2) and ('dead' in block or ('attack' in block and 'charge_seal' not in block and (not pierce))):
                        denied[m] = '封攻'
            if 'stuck' in block:
                denied[m] = '控制'
            t = self.rate((typ,), mine)
            same = bool(set(self.types((typ,))) & set(self.types(foe)))
            if cat in (1, 2) and power:
                i = 0 if cat == 1 else 2
                atk = self.pets[pid][2 + (cat == 2)] * stage(round(float(x[26 + i]) * 6))
                defence = float(own[12 + i + 1]) * 1000 * stage(round(float(x[20 + i + 1]) * 6))
                damage[m] = float(power * t * (1.5 if same else 1) * atk / defence)
            else:
                damage[m] = 0.0
            mf.append([attr, power / 200, priority / 5, t, same, m in shown, spent.get(m, 0), m == round(float(x[19]) * 40000), damage[m] / 200, cat == 1, cat == 2])
        sf, allowed = ([], [])
        for p in bag:
            if p and p not in bans and (p != pid) and (p not in hp or hp[p] > 0):
                allowed.append(p)
            if not p:
                sf.append(None)
                continue
            typ = self.pets[p][1]
            sf.append([p in hp, hp.get(p, 0), self.rate(typ, mine), self.rate(mine, typ)])
        rate = self.rate(mine, foe)
        extra = [x[12], x[13], x[14], x[8], x[15], rate, self.rate(foe, mine), 'attr' in block, 'attack' in block, 'stuck' in block, *x[20:32], *x[77:122]]
        return dict(me=me, pid=pid, bag=bag, bans=bans, allowed=allowed, hp=hp, shown=shown, moves=moves, denied=denied, block=sorted(block), damage=damage, mf=mf, sf=sf, extra=np.asarray(extra, dtype=np.float32))
