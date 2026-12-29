import json
import re
import sqlite3
from functools import lru_cache
from pathlib import Path
from paths import ENGINE
OLD = 1488
CLOCK = OLD
ACTION = CLOCK + 90
KNOWN = ACTION + 5 * 10
TOTAL = KNOWN + 6 * 55
ROWS = TOTAL + 2
WIDTH = 14
LIMIT = 48
BOARD = ROWS + WIDTH * LIMIT
EXTRA = BOARD + 19
ENDGAME_COLS = 9
OWN_CONFIG = EXTRA + ENDGAME_COLS
FOE_CONFIG = OWN_CONFIG + 6 * 6
EXTRA_COLS = ENDGAME_COLS + 6 * 6 + 6 * 17
D = EXTRA + EXTRA_COLS + 1
NAMES = ['蚩庸之锁', '蚀砚之泪', '群辉加护', '群芳加护', '神话', '消耗全部体力', '致命印记1', '致命印记2', '致命印记3', '致命印记4', '致命印记5', '渐烬·无时点', '渐烬·耗尽']
NAMED = 60000
UNKNOWN, UNKNOWN_MOVE, UNKNOWN_PET = (59999, 49999, 9999)
MOVED = 300000000
PUBLIC = json.loads((Path(__file__).resolve().parent / 'public21.json').read_text())
COMMENT = re.compile('//[^\\n]*|/\\*.*?\\*/|"(?:\\\\.|[^"\\\\\\n])*"', re.S)
NUMBER = re.compile("(?<![\\w.])\\d[\\d']*(?![\\w.])")
SUM = re.compile("(?<![\\w.])[\\w']+(?:\\s*[*+]\\s*[\\w']+)+(?!\\w)")
CONSTANT = re.compile("\\b(?:constexpr|const)\\s+(?:inline\\s+|static\\s+)*(?:int|auto|std::int32_t)\\s+(\\w+)\\s*=\\s*([\\w\\s+*'-]+);")

def collected():
    return json.loads((Path(__file__).resolve().parent / 'ids.json').read_text())

@lru_cache(None)
def sources():
    db = ENGINE / 'scripts/data/processed/seer_unity.sqlite'
    with sqlite3.connect(db.as_uri() + '?mode=ro', uri=True) as con:
        ids = {v for v, in con.execute('select id from effect_info union select effect_id from effect_icon') if v and v > 0}
    listed = [v['id'] for part in ('layers', 'first', 'states') for v in PUBLIC[part]]
    ids = ids.union(collected()['indexed_sources'], collected()['sources'], listed, range(NAMED, NAMED + len(NAMES)))
    if UNKNOWN in ids or any((MOVED <= v < MOVED + UNKNOWN_MOVE + 1 for v in ids)):
        raise RuntimeError('引擎用了留给未知编号或招式段的号，换一段')
    return ids | {UNKNOWN}

def moves(entries):
    return {m for v in entries for m in v['skills']}.union(collected()['moves'], [UNKNOWN_MOVE])

def carried(moves):
    with sqlite3.connect((ENGINE / 'scripts/data/processed/seer_unity.sqlite').as_uri() + '?mode=ro', uri=True) as con:
        rows = dict(con.execute('select id,side_effect from moves'))
    return sorted({v for m in moves for v in json.loads(rows.get(m) or '[]') if v > 0})

def tables(pool):
    seen = collected()
    return dict(mark_names={v: NAMED + i for i, v in enumerate(NAMES)}, sources=sorted(pool.source_ids), pets=sorted(pool.known_pets), moves=sorted(pool.move_ids), guarded=seen['guarded'], carried=carried(pool.move_ids), origins=seen['origins'], first=seen['first'], start=seen['start'], public=PUBLIC, unknown=dict(source=UNKNOWN, move=UNKNOWN_MOVE, pet=UNKNOWN_PET, moved=MOVED))
