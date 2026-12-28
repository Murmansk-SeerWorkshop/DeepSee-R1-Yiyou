#!/usr/bin/env python3
"""Build a fresh local database from the public Unity mirror and SeerAPI items."""
import json
import os
from pathlib import Path
import re
import sqlite3
import subprocess
import sys
import time
import urllib.request

from import_seer_unity_sqlite import DB, ROOT, import_battle_items

MIRROR = "c57f30d33f6c0e91fc481a388b613ecec6476dd5"
# Item identifiers used by the simulator, including the scenario inventories.
ITEM_IDS = (300011, 300013, 300014, 300016, 300017, 300018, 300079, 300157,
            300614, 300656, 300701, 300749, 300750, 300751, 300861)


def fetch_item(item_id):
    url = f"https://api.seerapi.com/v1/item/{item_id}"
    for attempt in range(4):
        try:
            request = urllib.request.Request(url, headers={"User-Agent": "DeepSee-R-Sim"})
            with urllib.request.urlopen(request, timeout=30) as response:
                data = json.load(response)
            break
        except (OSError, ValueError):
            if attempt == 3:
                raise
            time.sleep(2 ** attempt)
    if data["id"] != item_id:
        raise ValueError(f"Unexpected item from {url}")
    desc = data["desc"]
    item = dict(ID=item_id, Name=data["name"], Max=data["max"], Desc=desc)
    if hp := re.search(r"(\d+)点?(?:HP|体力)", desc):
        item["HP"] = int(hp[1])
    if pp := re.search(r"(\d+)(?:点PP|次$|点技能使用次数)", desc):
        item["PP"] = int(pp[1])
    if "所有异常状态" in desc:
        item["RemoveAllMonStat"] = 1
    if "解除烧伤状态" in desc:
        item["RemoveMonStat"] = 2  # Burn in the simulator's status enumeration.
    if "能力下降" in desc:
        item["RemoveBtLvDown"] = 1
    if len(item) == 4:
        raise ValueError(f"No supported effect in {url}")
    return item


def main():
    repo = ROOT.parent
    if (ROOT / "data").exists():
        sys.exit("scripts/data already exists. Use a fresh checkout.")
    items = [fetch_item(i) for i in ITEM_IDS]
    subprocess.run(["bash", "tools/ci/build_public_db.sh", MIRROR], cwd=repo,
                   env=dict(os.environ, PYTHON=sys.executable), check=True)
    raw = ROOT / "data/raw"
    if not json.loads((raw / "unity_json/pvpBan.json").read_text(encoding="utf-8"))["data"]:
        sys.exit("Empty pvpBan config")
    snapshot = raw / "official/Battleitem_seerapi.json"
    snapshot.parent.mkdir(exist_ok=True)
    snapshot.write_text(json.dumps({"Items": {"Item": items}}, ensure_ascii=False), encoding="utf-8")
    with sqlite3.connect(DB) as conn:
        if import_battle_items(conn) != len(items):
            raise ValueError("Incomplete battle item import")
    print(f"Ready: {DB}, pvpBan.json, {len(items)} battle items")


if __name__ == "__main__":
    main()
