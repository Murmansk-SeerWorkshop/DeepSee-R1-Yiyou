# 供其它脚本 source。所有路径都从包目录推出来，包放哪里都行。
root=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
export SEER_ENGINE=$root/engine PYTHONPATH=$root/see LD_LIBRARY_PATH=$root/build/sim${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
export OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1
