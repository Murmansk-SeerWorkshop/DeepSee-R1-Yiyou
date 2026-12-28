#!/usr/bin/env bash
# 从源码编译引擎、三个效果插件和训练用的库，并准备运行目录 play/。
# JOBS=并行数（每路约吃 1 GB 内存）；其余参数原样传给 cmake。
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
cd "$root"
export SEER_ENGINE=$root/engine
cmake -G Ninja -S see -B build -DCMAKE_BUILD_TYPE=Release -DSEER_ENGINE_DIR="$SEER_ENGINE" "$@"
ninja -j"${JOBS:-$(nproc)}" -C build arena
mkdir -p play
ln -sfn ../engine/scripts play/scripts
ln -sfn ../build/plugins play/resources
echo "编译完成"
