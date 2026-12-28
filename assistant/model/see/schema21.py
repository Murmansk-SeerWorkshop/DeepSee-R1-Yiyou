"""新增列都在旧的 1488 列和本局限额表之间。D-1 仍专用于 BP。"""
import json
import re
import sqlite3
from functools import lru_cache
from pathlib import Path
from paths import ENGINE

OLD=1488
CLOCK=OLD
ACTION=CLOCK+90
KNOWN=ACTION+5*10
TOTAL=KNOWN+6*55
ROWS=TOTAL+2
WIDTH=14
LIMIT=48
BOARD=ROWS+WIDTH*LIMIT
D=BOARD+19+1

NAMES=['蚩庸之锁','蚀砚之泪','群辉加护','群芳加护','神话','消耗全部体力',
       '致命印记1','致命印记2','致命印记3','致命印记4','致命印记5','渐烬·无时点','渐烬·耗尽']
NAMED=60000

UNKNOWN,UNKNOWN_MOVE,UNKNOWN_PET=59999,49999,9999
MOVED=300000000
PUBLIC=json.loads((Path(__file__).resolve().parent/'public21.json').read_text())

def collected():
    """已收集的编号：来源、招式、要靠空标记存活的监听。"""
    return json.loads((Path(__file__).resolve().parent/'ids.json').read_text())

@lru_cache(None)
def sources():
    db=ENGINE/'scripts/data/processed/seer_unity.sqlite'
    with sqlite3.connect(db.as_uri()+'?mode=ro',uri=True) as con:
        ids={v for v, in con.execute('select id from effect_info union select effect_id from effect_icon') if v and v>0}
    listed=[v['id'] for part in ('layers','first','states') for v in PUBLIC[part]]
    ids=ids.union(collected()['indexed_sources'],collected()['sources'],listed,range(NAMED,NAMED+len(NAMES)))
    if UNKNOWN in ids or any(MOVED<=v<MOVED+UNKNOWN_MOVE+1 for v in ids): raise RuntimeError('引擎用了留给未知编号或招式段的号，换一段')
    return ids|{UNKNOWN}

def moves(entries):
    """名单里的招，加上引擎实际造出、换出的招。"""
    return {m for v in entries for m in v['skills']}.union(collected()['moves'],[UNKNOWN_MOVE])

def carried(moves):
    """这些招带的全部效果编号，按引擎自带的数据库。"""
    with sqlite3.connect((ENGINE/'scripts/data/processed/seer_unity.sqlite').as_uri()+'?mode=ro',uri=True) as con:
        rows=dict(con.execute('select id,side_effect from moves'))
    return sorted({v for m in moves for v in json.loads(rows.get(m) or '[]') if v>0})

def tables(pool):
    """观察器用的公开口径和词表，随建局参数传入。"""
    seen=collected()
    return dict(mark_names={v:NAMED+i for i,v in enumerate(NAMES)},sources=sorted(pool.source_ids),
                pets=sorted(pool.known_pets),moves=sorted(pool.move_ids),guarded=seen['guarded'],carried=carried(pool.move_ids),
                origins=seen['origins'],first=seen['first'],start=seen['start'],public=PUBLIC,
                unknown=dict(source=UNKNOWN,move=UNKNOWN_MOVE,pet=UNKNOWN_PET,moved=MOVED))
