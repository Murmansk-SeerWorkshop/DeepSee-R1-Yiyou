#!/usr/bin/env bash
# 用法：./train.sh resume [其它 learn.py 参数]   从 $RUN 里步号最大的存档接着练
#       ./train.sh scratch [其它 learn.py 参数]  从随机初始化开始，$RUN 必须还没有存档
# 环境变量：RUN 运行目录；CONFIG 新目录用的设置；THREADS CPU 线程；LANES 环境组数；
# INFER_BATCH 每组同时打几局；MINIBATCH 每小批样本数；RATE 每小时费用（只用来算日志里的性价比，0=不算）；SIZE 模型大小（只对 scratch 有效）；SEER_CPU=1 只用 CPU。
set -euo pipefail
source "$(dirname "$0")/env.sh"
mode=${1:-}; shift || true
abs(){ case $1 in /*) echo "$1";; *) echo "$PWD/$1";; esac; }
RUN=$(abs "${RUN:-$root/runs/medium}")
CONFIG=$(abs "${CONFIG:-$root/configs/medium.json}")
THREADS=${THREADS:-$(nproc)} LANES=${LANES:-1} INFER_BATCH=${INFER_BATCH:-2048} MINIBATCH=${MINIBATCH:-2048}
mkdir -p "$RUN"
[ -e "$RUN/settings.json" ] || cp "$CONFIG" "$RUN/settings.json"
latest=$(find "$RUN" -maxdepth 1 -name 'step-*.pt' | sort | tail -1)
case $mode in
  resume) [ -n "$latest" ] || { echo "$RUN 里没有 step-*.pt"; exit 1; }
          from=(--resume "$latest");;
  scratch) [ -z "$latest" ] || { echo "$RUN 里已有 $latest，换一个 RUN 或改用 resume"; exit 1; }
          from=(--size "${SIZE:-medium}");;
  *) sed -n '2,6p' "$0"; exit 2;;
esac
export OMP_NUM_THREADS=$THREADS THREADS SEER_FORECAST=1
if [ "${SEER_CPU:-0}" = 1 ]; then
  mathargs=(--compile-mode none --precision float32)
else
  mathargs=(--compile-mode opt_v2 --precision bfloat16 --tf32)
fi
cd "$root/play"
exec python -u ../see/learn.py --run "$RUN" "${from[@]}" --bp --continuous --behavior-seconds 0 \
  --threads "$THREADS" --lanes "$LANES" --infer-batch "$INFER_BATCH" --minibatch "$MINIBATCH" \
  --rate "${RATE:-0}" --epochs 1 --waves 1 --split-forward --no-probe "${mathargs[@]}" "$@"
