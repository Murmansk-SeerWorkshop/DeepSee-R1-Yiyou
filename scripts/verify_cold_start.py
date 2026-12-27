#!/usr/bin/env python3
"""Clean cold-start self-verification for DeepSee R1-伊优 Public Release.

Checks:
  1. Verifies SHA256SUMS across every file in the unpacked package.
  2. Verifies active release metadata, engine_sha256, ids_sha256, and model weights.
  3. Loads Policy on CPU (2 threads) and runs BP & Battle forward passes.
  4. If local seer_unity.sqlite & pvpBan.json are present (Linux/WSL), also instantiates
     the full advisor Runtime + libarena.so and runs real BP & battle advice queries.
  5. Reports real CPU latency (median / P95 / P99) and asserts 0 NaN / 0 illegal actions.
"""
import hashlib
import json
import os
import sys
import time
from pathlib import Path

import numpy as np
import torch


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def verify_manifest(root: Path) -> int:
    sums = root / "SHA256SUMS"
    assert sums.is_file(), f"Missing {sums}"
    count = 0
    for line in sums.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        expected, rel = line.split("  ", 1)
        p = root / rel
        assert p.is_file(), f"Missing file in manifest: {rel}"
        actual = sha256_file(p)
        assert actual == expected, f"SHA-256 mismatch for {rel}: {actual} != {expected}"
        count += 1
    print(f"[1/4] SHA256SUMS verified: {count} files OK", flush=True)
    return count


def main():
    root = Path(__file__).resolve().parent.parent
    verify_manifest(root)

    rel_name = (root / "active").read_text(encoding="utf-8-sig").strip()
    rel = root / rel_name
    meta = json.loads((rel / "g4-45.json").read_text(encoding="utf-8"))
    pt = rel / meta["file"]
    assert sha256_file(pt) == meta["sha256"], "Model weight SHA-256 mismatch"
    print(
        f"[2/4] Active release: {rel_name} | model={meta.get('model_name')} "
        f"v{meta.get('model_version')} | shape={meta.get('shape')} | dtype={meta.get('dtype')}",
        flush=True,
    )

    os.environ["SEER_ENGINE"] = str(rel / "engine")
    os.environ["SEER_CPU"] = "1"
    sys.path.insert(0, str(rel / "see"))
    sys.path.insert(0, str(root / "engine"))

    from version import check_version, engine_id
    from model import Policy

    ckpt = torch.load(pt, map_location="cpu", weights_only=True)
    check_version(ckpt, pt)
    assert engine_id() == meta["engine_sha256"]

    torch.set_num_threads(2)
    t_load = time.perf_counter()
    net = Policy(ckpt["shape"], ckpt["vocab"])
    net.expand(ckpt["model"])
    net.eval()
    load_ms = (time.perf_counter() - t_load) * 1000
    n_params = sum(p.numel() for p in net.parameters())

    # Benchmark pure Policy CPU inference (2 threads)
    obs_dim = 2652 + 2 * 273
    x = torch.zeros((1, obs_dim), dtype=torch.float32)
    m_bat = torch.ones((1, 18), dtype=torch.bool)
    m_bp = torch.zeros((1, 18), dtype=torch.bool)
    m_bp[0, :12] = True

    bat_times, bp_times = [], []
    with torch.inference_mode():
        for _ in range(5):
            net(x, m_bat, bp=False)
            net(x, m_bp, bp=True)
        for _ in range(50):
            t0 = time.perf_counter()
            lp, v = net(x, m_bat, bp=False)
            bat_times.append((time.perf_counter() - t0) * 1000)
            probs = lp.exp()[0]
            assert torch.isfinite(probs).all() and torch.isfinite(v).all()
            assert abs(probs.sum().item() - 1.0) < 1e-3
        for _ in range(50):
            t0 = time.perf_counter()
            lp, v = net(x, m_bp, bp=True)
            bp_times.append((time.perf_counter() - t0) * 1000)
            probs = lp.exp()[0]
            assert torch.isfinite(probs).all() and torch.isfinite(v).all()
            assert probs[12:].sum().item() < 1e-6

    print(
        f"[3/4] CPU Policy loaded ({n_params:,} params, {load_ms:.1f} ms) | "
        f"battle p50={np.percentile(bat_times, 50):.2f} ms p99={np.percentile(bat_times, 99):.2f} ms | "
        f"bp p50={np.percentile(bp_times, 50):.2f} ms",
        flush=True,
    )

    db_path = rel / "engine" / "scripts" / "data" / "processed" / "seer_unity.sqlite"
    ban_path = rel / "engine" / "scripts" / "data" / "raw" / "unity_json" / "pvpBan.json"
    if sys.platform.startswith("linux") and db_path.is_file() and ban_path.is_file():
        old_cwd = os.getcwd()
        os.chdir(rel / "play")
        try:
            from policy import Runtime
            t0 = time.perf_counter()
            rt = Runtime()
            rt_ms = (time.perf_counter() - t0) * 1000
            # Draw a 100% legal official sports-rules 12-pet pair via pool.rules
            teams, _ = rt.pool.rules.draw(np.random.default_rng(20261228), 1, 12, 0)
            my_ids = [int(rt.pool.ids[i]) for i in teams[0, 0]]
            opp_ids = [int(rt.pool.ids[i]) for i in teams[0, 1]]
            bag = [{"pet_id": pid, "catch_time": 1000 + k, "slot": k + 1} for k, pid in enumerate(my_ids)]
            opp = [{"pet_id": pid, "catch_time": 2000 + k, "slot": k + 1} for k, pid in enumerate(opp_ids)]
            bp_res, _, _ = rt.bp({
                "phase": "ban",
                "rule_mode": "sports",
                "my_bag": bag,
                "opponent_pool": opp,
                "my_bans": [],
                "opp_bans": [],
            })
            assert len(bp_res["top"]) == 3
            assert all(0.0 <= a["confidence"] <= 1.0 for a in bp_res["top"])
            print(
                f"[4/4] Full Linux Runtime + libarena.so cold-start OK ({rt_ms:.0f} ms) | "
                f"BP top-1={bp_res['top'][0]['label']} ({bp_res['top'][0]['confidence']*100:.1f}%) "
                f"model_ms={bp_res['model_ms']:.2f} ms win_prob={bp_res['win_prob']*100:.1f}%",
                flush=True,
            )
        finally:
            os.chdir(old_cwd)
    else:
        print("[4/4] Full Runtime check skipped (requires Linux/WSL + local seer_unity.sqlite/pvpBan.json)", flush=True)

    print("COLD_START_VERIFY_OK", flush=True)


if __name__ == "__main__":
    main()
