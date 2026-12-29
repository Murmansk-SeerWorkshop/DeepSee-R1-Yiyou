import base64, datetime, json, os, struct, tempfile
from pathlib import Path
DAY = datetime.timezone(datetime.timedelta(hours=8))
TABLE = 'own-resistance.json'

def decode(a):
    if not isinstance(a, (list, tuple)) or len(a) != 14 or any((type(x) != int or not 0 <= x < 2 ** 32 for x in a)):
        return None
    if a[10] != 2 or a[9] > 100 or any((x >> 16 > 30 or (x >> 16) + (x & 65535) > 30 for x in a[:3])):
        return None
    row = []
    for x in a[3:9]:
        kind, level, extra = (x >> 16, x >> 8 & 255, x & 255)
        if kind > 44 or level > 30 or extra:
            return None
        row.extend((kind, 5 + level + max(0, level - 15)))
    if len(set(row[::2])) != 6:
        return None
    return row + [a[9]]

def common(cfg):
    r = cfg['resistance']
    choice = r['normal' if r['highProbability'] <= 0.5 else 'high']
    control = sorted(r['frequency'], key=r['frequency'].get, reverse=True)
    row = []
    for group, order in [('control', control), ('uncontrol', r['weak'])]:
        values = choice[group]
        for j in range(3):
            row.extend((int(order[j]), values[j]) if j < len(values) else (0, 0))
    return row + [r['completeImmunity']]

def packet(r):
    if r.get('direction') != 's2c' or r.get('masked') or r.get('cmd') not in (2504, 2407) or (not r.get('body')):
        return
    b = base64.b64decode(r['body'], validate=True)

    def u(p):
        return struct.unpack_from('>I', b, p)[0]

    def check(p):
        if p >= len(b):
            raise ValueError('short packet')
        return p
    start = r['cmd'] == 2504
    pos = 8 if start else 0
    own = None
    for _ in range(2 if start else 1):
        seat, pid = (u(pos), u(pos + 4))
        if not start and seat != 1:
            return
        off = pos + (44 if start else 44 + 8 * u(pos + 40))
        if seat == 1:
            if own or pid <= 0:
                return
            own = (pid, list(struct.unpack_from('>14I', b, off)))
        elif seat != 2:
            return
        p = off + 60
        n = u(p)
        p += 4
        for _ in range(n):
            p += 24
            p += 1 + 3 * b[check(p)]
        p += 20 if start else 12
        p += 4 + 4 * u(p) + (12 if start else 24) + 6
        p += 1 + 3 * b[check(p)]
        pos = p + 4 + 8 * u(p) + (44 if start else 48)
    if pos != len(b) or not own:
        return
    pid, raw = own
    ts = r['ts']
    date = datetime.datetime.fromtimestamp(ts, DAY).date().isoformat()
    return (pid, raw, ts, date)

def entries(path, limit=None, offset=0):
    with path.open('rb') as f:
        f.seek(offset)
        while (line := f.readline()):
            if not line.endswith(b'\n') and limit is not None:
                return
            try:
                r = json.loads(line)
                if limit is not None and r['seq'] > limit:
                    return
                item = packet(r)
            except (ValueError, IndexError, KeyError, TypeError, OverflowError, struct.error, OSError):
                item = None
            yield (f.tell(), item)

def save(path, table):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile('w', dir=path.parent, delete=False) as f:
        try:
            json.dump(table, f, separators=(',', ':'))
            f.close()
            os.replace(f.name, path)
        finally:
            Path(f.name).unlink(missing_ok=True)

def seed(logs):
    found = {}
    for p in logs.glob('[0-9]*/packets.jsonl'):
        if not p.parent.name.isdecimal() or p.parent.is_symlink() or p.is_symlink():
            continue
        for _, event in entries(p):
            if not event:
                continue
            pid, raw, ts, date = event
            if pid not in found or ts > found[pid][0]:
                found[pid] = (ts, date, raw)
    return {str(pid): [day, raw] for pid, (_, day, raw) in found.items() if decode(raw) is not None or not any(raw)}

class Own:

    def __init__(self, logs, cfg):
        self.logs = logs
        self.path = logs.parent / TABLE
        self.guess = common(cfg)
        self.bid = None
        self.table = {}
        try:
            if self.path.is_symlink():
                raise OSError()
            for k, v in json.loads(self.path.read_bytes()).items():
                if not k.isdecimal() or len(v) != 2:
                    continue
                date, raw = v
                datetime.date.fromisoformat(date)
                if decode(raw) is not None or raw == [0] * 14:
                    self.table[k] = v
        except (OSError, ValueError, TypeError, AttributeError):
            pass
        if not self.path.is_symlink():
            try:
                known = seed(logs)
                for k, v in self.table.items():
                    if k not in known or known[k][0] < v[0]:
                        known[k] = v
                if known != self.table:
                    self.table = known
                    if known:
                        save(self.path, known)
            except OSError:
                pass

    def feed(self, msg):
        b = msg['battle']
        bid = b['battle_id']
        if type(bid) is not int or bid <= 0:
            return
        if bid != self.bid:
            self.bid = bid
            self.offset = 0
            self.live = {}
            self.shown = False
        own = b['players']['player']['pets']
        ids = {p['pet_id'] for p in own}
        changed = []
        dirty = False
        seq = (msg.get('source') or {}).get('seq') if isinstance(msg.get('source'), dict) else None
        if type(seq) is int:
            try:
                for offset, event in entries(self.logs / str(bid) / 'packets.jsonl', seq, self.offset):
                    self.offset = offset
                    if not event:
                        continue
                    pid, raw, ts, day = event
                    if pid not in ids:
                        continue
                    k = str(pid)
                    prev = self.table.get(k)
                    self.live[pid] = raw
                    if decode(raw) is None and any(raw):
                        continue
                    if prev != [day, raw]:
                        if prev and prev[1] != raw:
                            changed.append(dict(pet_id=pid, old=prev[1], new=raw))
                        self.table[k] = [day, raw]
                        dirty = True
            except OSError:
                pass
        if dirty and (not self.path.is_symlink()):
            try:
                save(self.path, self.table)
            except OSError:
                changed.append(dict(error='抗性表写入失败'))
        for p in own:
            pid = p['pet_id']
            k = str(pid)
            if pid in self.live:
                raw = self.live[pid]
                source = '本局'
            elif decode(p.get('resist')) is not None:
                raw = p['resist']
                source = '开局'
            elif k in self.table:
                raw = self.table[k][1]
                source = '上次'
            else:
                raw = None
                source = '估'
            row = decode(raw)
            if raw == [0] * 14 and source in ('本局', '上次'):
                row = raw[:13]
                source += '未开启'
            if row is None:
                row = self.guess
                source = '估'
            p['own_resistance'] = row
            p['source_own'] = source
        if changed:
            b['changed_own'] = changed
