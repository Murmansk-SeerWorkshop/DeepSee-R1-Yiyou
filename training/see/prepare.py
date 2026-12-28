"""只读使用包内的成品 SQLite。play/ 私有，避免部署到引擎源码。"""
import hashlib
import sqlite3
from pathlib import Path
from paths import ENGINE

root=Path(__file__).resolve().parents[1]
run=root/"play"
db=ENGINE/"scripts/data/processed/seer_unity.sqlite"
with sqlite3.connect(db.as_uri()+"?mode=ro",uri=True) as con:
    print("直接使用引擎库",db,hashlib.file_digest(db.open("rb"),"sha256").hexdigest())
    for name in ("battle_items","custom_equip_stats","title_stats"):
        print(name,con.execute("select count(*) from "+name).fetchone()[0])
    print("药剂",con.execute("select item_id,name from battle_items order by item_id").fetchall())
    print("装备",con.execute("select item_id,count(*) from custom_equip_stats where pvp=1 and target_monster=0 group by item_id").fetchall())
for dst,src in [(run/"scripts/data/processed/seer_unity.sqlite",db),(run/"resources",root/"build/plugins")]:
    dst.parent.mkdir(parents=True,exist_ok=True)
    if dst.is_symlink() and dst.resolve()==src.resolve():
        continue
    dst.symlink_to(src,target_is_directory=src.is_dir())
