#!/usr/bin/env bash
# 用法：./exam.sh duel 甲.pt 乙.pt 输出目录 [对数]   两个存档对打，阵容随机，双方换边各打一次
set -euo pipefail
source "$(dirname "$0")/env.sh"
abs(){ case $1 in /*) echo "$1";; *) echo "$PWD/$1";; esac; }
export OMP_NUM_THREADS=${THREADS:-$(nproc)}
case ${1:-} in
  duel) a=$(abs "$2"); b=$(abs "$3"); o=$(abs "$4"); cd "$root/play"
        exec python -u ../see/evaluate.py "$a" "$b" --out "$o" --pairs "${5:-3000}";;
  *) sed -n '2p' "$0"; exit 2;;
esac
