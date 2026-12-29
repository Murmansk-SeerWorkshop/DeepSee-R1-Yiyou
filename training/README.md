# DeepSeer V1.5 训练底座 · 第 17235 步

用赛尔号 6 对 6 模拟对战训练一个会禁选、换人、出招和用药的策略。你可以从第 **17235 步**接着练，也可以从零开始，再让两个存档换边对打。完整档累计 **35,297,280 局**，约 **2,070 万参数**，覆盖 236 只精灵。**第 17235 步没有单独考过。**

对战引擎由 **zhr 等人的 [simulation-battle-system](https://github.com/deepdiver-997/simulation-battle-system)** 改写而来。这里用的是与存档配套的引擎。来源、改动和许可见 [NOTICE](NOTICE)，游戏数据见 [ASSET_AUDIT.md](ASSET_AUDIT.md)。

**机器要求**　Linux x86_64、Bash、Python 3.12（带 venv）、支持 C++20 和 OpenMP 的 g++ 13、SQLite 3 开发库。Ubuntu 可先安装 `g++ libsqlite3-dev python3-venv`。编译每路约需 1 GB 内存。CPU 就能走完以下三步。长期训练建议用 NVIDIA 显卡，单卡显存参考见下文。

## 三步跑通

仓库只放源码和配置。从 [Releases](https://github.com/twangrbag/DeepSeer/releases) 下载 **DeepSee-R-Training-17235.tar.gz** 和 **SHA256SUMS.txt**，放进同一个空目录。压缩包已经包含代码、数据库、完整档和推理档。在这个目录打开终端，以下命令在同一个 Bash 窗口依次执行。

### 1. 核验并安装 CPU 环境

```bash
sha256sum -c SHA256SUMS.txt
tar -xzf DeepSee-R-Training-17235.tar.gz
cd DeepSee-R-Training-17235
python3 -m venv .venv
. .venv/bin/activate
python -m pip install torch==2.11.0+cpu --index-url https://download.pytorch.org/whl/cpu
python -m pip install -r requirements.txt
```

### 2. 编译并检查两个存档

```bash
JOBS=8 ./build.sh
source env.sh
python tools/check.py runs/medium/step-00017235.pt models/DeepSee-R-17235-inference.pt
```

内存紧张就把 `JOBS` 调低。应看到「编号表一致 True」，两个档都应显示「版本一致 True」「坏数 0」。只有完整档可以恢复优化器。引擎摘要覆盖源码和资源定义，修改注释也会导致校验失败。版本不一致时先确认文件都来自同一发行包。

### 3. 用 CPU 接着练一步

```bash
SEER_CPU=1 THREADS=2 INFER_BATCH=8 MINIBATCH=128 ./train.sh resume --until 17236
tail -n1 runs/medium/train.jsonl | python -c "import json,sys; r=json.load(sys.stdin); print(r['step'], r['games'], r['skipped'], r['discard'], r['unknown']['count'])"
```

第一次应从 17235 恢复，输出 `17236 35297288 0 0 0`。最后三列分别是跳过更新、弃局和未知编号。试跑会写入新档，后续 `resume` 自动选择运行目录下步号最大的完整档。若要用原档开始正式训练，另解一份到空目录。

## 从零跑两步，再检查双进程

```bash
SEER_CPU=1 RUN=runs/scratch THREADS=2 INFER_BATCH=8 MINIBATCH=128 ./train.sh scratch --until 2
SEER_CPU=1 python 多卡自检.py 2
```

从零开始请用空的运行目录。双进程自检另开临时目录，用小模型从零跑一步再恢复一步，检查两份参数一致、随机流不同和计数正确。CPU 使用 Gloo，只覆盖 CPU 同步。

## 对手和训练数据

我们训练后期按约一成的概率安排开源项目 [Fight Lab](https://github.com/delightedMaster/seer-fight-lab) 当对手，公开版没有带。公开版也没有真实对手阵容和配套装备样例，所以接着练时的对手分布与原训练线不完全一样。下文的性能、实验和成绩均来自此前私下带陪练的训练线，不能当作公开版复测结果。

* 每局从 12 只候选中禁选，双方各上 6 只。前 500 万局，自战、历史档、偏爱换人的规则策略、随机策略依次占 45%、20%、25%、10%。此后分别为 65%、30%、5%、0%。
* `runs/medium/` 和其 `history/` 下的 `step-*.pt` 构成历史池。超过 20 份时，八成从最近 20 份抽，两成从全池抽。发行包只附最新档，练出新档后池子随之增长。原训练线曾有 190 份历史档，跨度为第 11532 至 16831 步。第 16321 至 16818 步有一批因程序错误作废。没有测过缩小池子对胜率的影响。
* 从零训练时熵系数从 0.036 线性降至第 5,000 万局的 0.008，前 1,000 万局不低于 0.03。续训沿用存档中的进度。`see/new_pets_curriculum.json` 在约 3,000 万局后暂时提高部分精灵的抽样权重。
* 原训练线中途多次更改规则和模型表，没有从零到现在的同版本完整曲线。

## 用显卡长期训练

另解一份到空目录，按第一步建好环境，将 CPU 版 PyTorch 安装命令换成 `python -m pip install torch==2.11.0 --index-url https://download.pytorch.org/whl/cu128`，确认驱动兼容，再装其余依赖并做第二步。以后回到包目录先执行 `. .venv/bin/activate` 和 `source env.sh`。

**未验证**　公开版显卡续训、十卡 NCCL 通信、多卡下的计算图编译、48 GB 卡和 80 GB 以上卡的放大参数、十卡吞吐量及学习效果。

```bash
unset SEER_CPU
./train.sh resume
```

默认使用 medium 模型，单卡每步 2048 局、小批 2048、bfloat16。从随包完整档续训，学习率读运行目录 `settings.json` 的 `lr`，默认 6e-5。第一次编译计算图需要等待。用 `--until` 指定结束步号。另开终端执行 `touch runs/medium/STOP` 会在当前步完成后存档退出，重启前移走 STOP。

* 每 3 分钟自动存一次完整档，约 250 MB，不自动清理。按原速度每小时约新增 5 GB。用 `python tools/slim.py 完整档 小档` 可生成约 83 MB 的历史对手档，续训仍要留完整档。
* 从零练可用 `SIZE=medium RUN=runs/new ./train.sh scratch`。另有 small（256、6 层、8 头）和 large（640、12 层、10 头，约 6,070 万参数），续训以存档形状为准。从零启动的学习率是 `see/ppo.json` 的 1.2e-4，不读 `settings.json`；之后再用 `resume`，会改按 `settings.json` 的值。
* 运行目录中的 `settings.json` 优先，新目录从 `configs/medium.json` 复制。脚本参数 `MINIBATCH` 覆盖设置中的小批大小。

### 读日志

每步一行，见 `runs/medium/train.jsonl`。第 16832～16869 步用 96 GB RTX PRO 6000 级别的显卡、48 线程，有以下记录。

|项|值|
|---|---|
|速度|后 20 步均 302 局/秒，一步 6.77 秒（模拟 0.66、推理 1.75、更新 3.53）|
|策略损失 `loss[0]`|均值 +0.0014，在 −0.0013～+0.0031 之间|
|熵|0.92～0.94|
|对战估值误差 `fresh_value_mse.battle`|0.487|
|预测头损失 `forecast_loss`|0.056|
|对 Fight Lab 胜率|天梯阵 54.3%（3,784 局），主力阵 51.0%（3,953 局）|
|`discard` 增量、`unknown`、`skipped`|全 0|

`unknown.count` 或 `skipped` 不是 0、熵突然大跌、策略损失长期到 0.01 以上，都应该停下来查。

### 按显存和卡数调整

先说已经实测过的，都是一步 2048 局、小批 2048：

|显卡|模型|显存峰值|速度|
|---|---|---:|---:|
|24 GB（4090）|medium|约 13 GB，保留到约 22 GB|早期版本每步约 13 秒，约 156 局/秒|
|96 GB|medium|约 15 GB|原训练线 302 局/秒|
|96 GB|large|约 31 GB|早期版本约 102 局/秒|

瓶颈一直在显卡，不在 CPU：原训练线一步里模拟只占约一成（48 线程时）。CPU 线程数对速度的影响没有单独量过，先按「总核数 ÷ 训练个数」平分。

|单卡显存|建议起点|
|---|---|
|24 GB|就用默认参数，`medium`。放不下 `large`。|
|**48 GB**|先用默认跑通，记下 `peak_mib`。然后可以试 `LANES=2`（每步 4096 局），或 `LANES=2 MINIBATCH=4096`。`large` 按上表约 31 GB，可试从零练，需先看实测峰值。|
|80 GB 以上|`LANES=2`～`4`，`MINIBATCH=4096`～`8192`；或直接上 `large`。|

48 GB 和 80 GB 两行里放大后的组合**没有实测过**，是按上表推的，先跑 3 步看显存再定。

- `LANES`：环境组数。每步局数 = `LANES × INFER_BATCH`。放大每步局数优先加它：编译好的推理图最大按 2048 行切档，`INFER_BATCH` 超过 2048 会退回不编译的慢路。
- `MINIBATCH`：显存主要由它决定。加大后每步更新次数变少，学习会变慢，通常要配合提高学习率。
- 续训的学习率在 `$RUN/settings.json` 的 `lr`，从零启动的在 `see/ppo.json` 的 `lr`。小批翻倍时，保守做法是先不动，看几百步；要加，按小批倍数的平方根加（翻倍约乘 1.4），不要一次加满。
- `THREADS`：默认用全部核。一台机器跑几个训练时要自己分。

多卡同步请看[单机多卡训练](多卡.md)。先自检，再两卡短跑，再十卡试跑。十张卡各打 2048 局，每步合计采样 20480 局。更新时对战和禁选分开，按小批依次进行，每个小批都先平均各卡梯度，再共同更新模型。同样局数下更新次数变少，请固定旧档比较再决定是否提高学习率。独立跑十组实验时用 `tools/fork.py` 分开随机流，十个目录的存档合计约每小时 50 GB。

## 让两个存档对打

在 CPU 上完成前三步后可直接运行以下命令。双方用相同阵容和种子换边，输出到新目录。

```bash
SEER_CPU=1 THREADS=2 ./exam.sh duel runs/medium/step-00017236.pt models/DeepSee-R-17235-inference.pt exam-out 8
```

CSV 逐局记录，JSON 的 `all.win_rate` 是甲方胜率，`discard` 应为 0。同名结果已存在时换新目录。8 对只用来检查流程。测成绩时固定几个旧档作参照，1,000 对（2,000 局）的误差约为 ±2 个百分点。

## 试过、不要再走的路

|做法|结果|
|---|---|
|**`--async-pipeline`（一边更新一边采样）**|**不要开。** 更新用的数据落后一步，策略损失从 +0.0012 涨到 +0.030，约 25 倍。练了约 500 步后，对 Fight Lab 主力阵降 6.65 点，对正常的旧档（第 16137 步）只有 42.55%，天梯阵容卷降 7.50 点。关掉后策略损失回到 +0.0012，那批档全部作废。代码里开关还在，默认关。|
|模型内部多循环一遍（循环 Transformer）|对不循环的 51.0% ±1.1，没过线；第二遍几乎没被用上，每步却多花 49%～57% 的时间。没有并入。|
|R-NaD（往纳什均衡靠的正则）|160 步对照，最差一项低 3.4 点（区间 −6.9～+0.65），每步慢约 17%。没有并入。只试了一个种子。|
|给练好的模型直接加深到 12 层再续练|80 步后对起点只有 33.9% ±1.0，同样局数不加深的是 34.9% ±1.0，没有好处，熵还突然跳高。原因推断是新层一上来就用满学习率。大模型请从零练。|
|`--fp8`|从没正式用过，也没有单独评估，还要另装 torchao。|

## 以往成绩和短板

这些是私下带陪练的训练线测得的旧成绩。第 17235 步没有单独考过。

|哪一步|对手|成绩|
|---|---|---|
|14669|Fight Lab，双方都用天梯阵|1000 局 772 胜 66 平 162 负|
|14669|Fight Lab，它用主力阵|1000 局 713 胜 96 平 191 负|
|14912|14669，普通阵容 / 天梯阵容，各 1000 局|68.00% / 50.75%（原记录成绩，平局怎么算没有留底）|
|16137|14669 / 15179 / 15660，用真人常见阵容|52.7% / 51.3% / 51.0%（各 ±2.4）|

各行的规则版本、考法和计分不完全一样，不能横着比，也不能直接和本包 `exam.sh` 输出的 `win_rate` 比，后者只算赢的局，不算平局。

已知短板：

- 热门阵容进步很慢：第 14912 步对第 14669 步，普通阵容原记录成绩 68.00%，天梯阵容只有 50.75%。
- 被控住时偏爱换人、少用解控药。第 16137 步在一批被控局面里 74.0% 选换人、19.8% 吃解控药。
- 估值偏乐观：报出的胜率比实际偏高。
- 引擎规则是照客户端数据和说明文字复刻的，和真实游戏仍有少数差异。
- 包里没有引擎的场景测试，改规则后请自己写用例核对。

## 目录

|位置|内容|
|---|---|
|`engine/`|对战引擎源码和数据库（`engine/scripts/data/processed/seer_unity.sqlite`）|
|`多卡.md`、`多卡自检.py`|多卡同步训练的说明和自检|
|`see/`|训练代码；`parallel_ppo.py` 多卡同步，`learn.py` 主循环，`model.py` 网络，`rollout.py` 采样，`arena.cpp` 引擎和 Python 的接口|
|`see/builds.json`|精灵池、配招、刻印、套装的抽样权重（阵容培养配置）|
|`see/ids.json`、`vocab.json`|编号表、词表|
|`see/public21.json`|哪些信息对手看得到|
|`see/ppo.json`、`configs/`|超参数，运行目录的 `settings.json` 优先|
|`models/DeepSee-R-17235-inference.pt`|推理档，不能续训|
|`runs/medium/`|最新完整档和设置|

引擎里有些文件名带 `swarm`、`k4xx` 之类的批次号，只是当初分批写的编号，没有别的含义。**不要改名**：注册先后和文件名顺序有关，改名可能改变规则。

`see/watch.py` 里有一段定时自评，需要包里没有的脚本，`train.sh` 已用 `--behavior-seconds 0` 关掉。
