# DeepSeer-Sim

DeepSeer-Sim (formerly DeepSee R-Sim) is a C++20 simulator for turn-based Seer battles. It extends [simulation-battle-system](https://github.com/deepdiver-997/simulation-battle-system) by zhr with additional rules, regression scenarios and a seeded command-line player. Game data is downloaded and processed locally.

本项目在本地模拟赛尔号精灵对战。命令行程序让双方从合法行动中随机选择，输出胜负、回合数和存活数。开发者也可以编译服务端，接入自己的客户端。本目录不含训练程序、模型权重或实战客户端。这里的引擎版本与仓库中 R1 模型配套的引擎不同，R1 模型不能直接装到这一版上。

项目基于 zhr 的 [simulation-battle-system](https://github.com/deepdiver-997/simulation-battle-system/tree/78049265b49cda9c0df2e118c035fb1fbd2f0e2b)。相对该版本，增加了 `sim_selfplay`、187 个插件目录下的 C++ 源文件和 146 个 C++ 场景，扩展了觉醒面板、药剂、技能和魂印结算。文件数不代表独立规则数。

## 从零跑一局

需要 Linux 或 macOS、Git、支持 C++20 的编译器、CMake 3.18 以上、Ninja、SQLite 3 命令行和开发头文件、Bash、带 venv 和 pip 的 Python 3.12。Ubuntu 对应的软件包有 git、g++、cmake、ninja-build、sqlite3、libsqlite3-dev 和 python3.12-venv。macOS 需要 Xcode Command Line Tools 及上述工具。请在能访问 GitHub、PyPI 和 SeerAPI 的环境操作。

```bash
git clone https://github.com/twangrbag/DeepSeer.git
cd DeepSeer/sim
python3 -m venv .venv
.venv/bin/python -m pip install -r tools/ci/public-db-requirements.txt
.venv/bin/python scripts/setup_data.py
cmake -S . -B build -G Ninja
cmake --build build --parallel 2 --target sim_selfplay sim_server moves_plugin_deploy soul_plugin_deploy suit_plugin_deploy
./build/sim_selfplay --lineup examples/duel.json --from 1002 --count 1
```

CSV 数据行就是一局结果。`winner` 为 0 表示 side1 胜，1 表示 side2 胜，-1 表示平局。`reason` 为 wipeout 表示全灭，round_limit 表示达到回合上限后按存活数结算。示例中双方各一只精灵。可修改 [阵容文件](examples/duel.json)，每方使用 1 至 6 只，每只填五个技能编号。连续对战时增大 `--count`，种子由 `--from` 逐局加一。加 `--signatures` 可记录逐次决策和终局签名。

请在仓库的 `sim/` 子目录运行后续命令。三个部署目标会把插件复制到 resources 下。建库脚本从 [SeerAPI Unity 镜像](https://github.com/SeerAPI/seer-unity-assets/tree/c57f30d33f6c0e91fc481a388b613ecec6476dd5) 下载指定版本，解码出 `scripts/data/raw/unity_json/pvpBan.json`，导入 `scripts/data/processed/seer_unity.sqlite`，重放 SQL 修正。药剂由 [SeerAPI](https://api.seerapi.com/v1/item/300749) 按编号实时取得，接口内容可能变化。为防覆盖，已有 scripts/data 时请在另一份全新检出里建库。

## 测试

接着上面的步骤，编译并运行药剂场景。

```bash
cmake --build build --parallel 2 --target sim_scenario_115_medicine_system
./build/sim_scenario_115_medicine_system
```

本次在 Linux 上用整理前的引擎合跑了 1,218 个场景，922 个通过，296 个未过。对照规则修订记录，184 个未过场景涉及旧预期或不再适用的测试前提。另有 4 个缺材料，4 个超时，6 个在补齐数据或更换输出目录后单独复跑通过，98 个仍待查。随源码分发的 1,198 个场景中，首轮 909 个通过，289 个未过。这组数用的是项目自己维护的数据库。按上文建出的公开数据库还缺部分新技能的归属和选择规则，会有更多场景因「技能不属于该精灵」等原因未过，这类失败不代表规则写错。详见[未过场景清单](docs/未过场景.md)。

**运行其他场景请设超时和日志上限。** 8510、8580、8660 在双方同时倒下时可能反复等待补位，2840 也出现过超时。Linux 上快速排查时用 GNU `timeout 10` 启动单个场景，在 Bash 子进程内将日志文件限制为 50 MiB，操作见清单。

其他场景按 test/scenario 里的源文件名选择目标，去掉 .cpp 后在前面加 sim_。测试时请保留断言。当前包含 1,198 个 C++ 场景，其中 19204、19207 和 25155 还需要外部阵容文件，未随仓库分发。本目录的 .github/workflows 保留了建库、示例和场景检查配置。GitHub Actions 只从仓库根目录发现工作流，这些配置在 sim/ 下不会自动运行。上游的 web、deploy 目录原样保留，未在本分支验证。

## 验证范围与声明

大量自对弈使用的正式精灵池共 [157 只](docs/对战验证范围.md)。池外精灵未充分验证。即使在池内，技能组合、概率、取整和触发顺序也可能与真服有偏差。示例的随机选择不代表对战强度。Linux 是本目录的复现平台，macOS 未实测。

这是独立研究项目，与上海淘米网络科技有限公司无关，与 DeepSeek（深度求索）公司无关。本目录不分发官方原始资源包、图片或成品数据库，只含规则编号、参数、修正 SQL 和测试样例。游戏相关权利归原权利人。请遵守上游的使用声明，勿用于外挂、自动操作官方客户端、代练代打或训练用于这些用途的程序。

感谢 [seer-fight-lab](https://github.com/delightedMaster/seer-fight-lab) 提供规则核对参考。引擎沿用 Apache-2.0，见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)。上游贡献指南、[PROVENANCE.md](PROVENANCE.md) 及历史文档是上游当时的存档，描述其原开发流程，本目录的建库和构建请以上文为准。
