# DeepSeer

![DeepSeer](docs/banner.jpg)

DeepSeer 就是 Deep Seer，Seer 正是赛尔号的英文名。它原来叫 DeepSee R，已经发布的安装包打开后和部分源码里还是这个名字。这里有两款给玩家提供禁选和出招建议的本地助手，以及给开发者的对战模拟器。

## 选一个模型

V1、V1.5 是训练底座的代号，后面的数字是训练了多少万局。伊优是跟着巴鲁斯学出来的，写的是它老师练的局数。带 rev2 的是同一个模型重新出的安装包。

| 模型 | 参数 | 权重 | 对 R6 得分率 | 选人 / 对战中位耗时 | 适合谁 | Windows x64 |
|---|---:|---:|---:|---:|---|---|
| [V1.5-伊优-3304](models/yiyou/README.md) | 425.5 万 | 8.18 MiB | 74.35% | 44.27 / 14.42 ms | 更小更快，建议先试这个 | [下载](https://github.com/twangrbag/DeepSeer/releases/tag/yiyou-v1.5.0) |
| [V1.5-巴鲁斯-3304](models/balusi/README.md) | 2,070.0 万 | 39.55 MiB | 75.00% | 205.22 / 49.17 ms | 想用最大的模型，电脑较好 | [下载](https://github.com/twangrbag/DeepSeer/releases/tag/balusi-v1.5.0) |
| [V1.5-巴鲁斯-4484-thinking-rev3](models/balusi/README.md) | 2,070.0 万，另含推演组件 | FP32 | 未单测 | 见模型页 | 练得最久，出招带推演 | [下载](https://github.com/twangrbag/DeepSeer/releases/tag/balusi-v1.5.0-4484-thinking-rev3) |
| [DeepSeer V1.5-巴鲁斯-3304-thinking-preview-rev2](models/balusi/README.md) | 巴鲁斯同档 | FP32，另含推演组件 | 未单测 | 见模型页 | 想试推演和新版文字小窗 | [下载](https://github.com/twangrbag/DeepSeer/releases/tag/balusi-v1.5.0-thinking-preview-rev2) |

两款 thinking 版默认开启推演，可关闭。先看小窗的原建议，最多等 5 秒。双方都要穿已支持的成套装备才能推演。表中原版的模拟成绩和耗时不代表 thinking 版。

两款原版都认识 236 只精灵，用同一套对战引擎。耗时在同一台 Windows 11、Ryzen 9 9950X3D 电脑上回放一局测得，从发出请求到收到建议，测的时候机器上还有别的任务。伊优的教师就是表里这一版巴鲁斯，它在训练后期用 Fight Lab V7 R6 竞技档陪练，约占一成对局，陪练动作不进参数更新。表中各测 1,000 局，平局计半分，不能当作对陌生对手的胜率。

两款直接对打 1,000 局，巴鲁斯得分率 51.95%，95% 区间 49.04%–54.86%，实力接近。胜平负见模型页。

## 怎么用

下载所选模型的 Windows 压缩包，完整解压到可写目录，再双击「启动助手.bat」。不用另装 Python。游戏未自动打开时请手动启动。助手读取本机游戏的战斗通信，只在本机给建议，操作由玩家完成。日志可能含对局信息，请勿公开。巴鲁斯-2421-rev2 已有玩家在 Windows 11 上用它打完两局真实对局；两款 3304 都走完过整局回放，还没有打过真实对局。

实战监听需要管理员授权。Windows 11 可直接使用。Windows 10 22H2 和未更新的 Windows 11 缺少新版监听接口时，录制器会自动改用系统自带的备用方式。备用方式已在 Windows 10 22H2（19045.3803）和 Windows 11 24H2（26100.1）的虚拟机上测过，还没有在这两种系统上打过真实对局。第一次打开较慢，可能要等一分钟左右。

如果监听失败，请先检查 `logs/recorder-startup.log` 中是否有个人信息，删去个人信息后，再把这份日志的内容反馈到 GitHub。其他日志可能包含账号或对局内容，请勿上传整个 `logs` 目录，想发对局请用「导出对局」。

## 导出对局

打完几局后，小窗在「等你开局」和一局结束时会显示「导出对局」。点一下，本机的对局日志会清洗后打成一个 zip，放在解压目录的「导出」文件夹里。最多 20 MB，装不下时只留最近的局。

- **去掉的**：米米号、昵称、Windows 用户名、电脑名、本机路径和 IP。局号换成 1、2、3，时间换成从该局开始算的秒数。
- **留下的**：双方的精灵、技能、套装、称号、每回合操作和小窗给过的建议，还有胜负、包版本和 Windows 版本号。

小窗不会自动上传。愿意帮我们改进模型，就把 zip 拖进 [GitHub 新议题](https://github.com/twangrbag/DeepSeer/issues/new)的输入框再提交，里面的「请先看.txt」写了步骤。提交后所有人都能下载，发来即表示同意我们用它改进模型和规则。不想发，直接删掉即可。

## 自己训练

[训练底座](training/README.md)提供 6 对 6 自博弈和禁选训练代码。想从第 17235 步继续，或从零开始，请从 [Releases](https://github.com/twangrbag/DeepSeer/releases) 下载训练包。里面有配套的引擎、数据库和完整存档，Linux 上用 CPU 就能试跑。

## DeepSeer-Sim

[DeepSeer-Sim](sim/README.md) 是给开发者的 C++ 对战模拟器，能在命令行按固定种子自动对战，照说明建好数据库就能跑。它基于 zhr 的 simulation-battle-system 改写，保留了上游提交历史。

[小窗与模型专用源码](assistant/README.md)供查阅，仓库不能直接启动助手。模型只认打包时的引擎，不能直接替换成 DeepSeer-Sim 的版本。

感谢 [simulation-battle-system](https://github.com/deepdiver-997/simulation-battle-system) 的贡献者。助手引擎在该项目上大幅改写，沿用 [Apache-2.0](LICENSE)，模型权重也按 Apache-2.0 提供。详见 [NOTICE](NOTICE) 和[数据范围](ASSET_AUDIT.md)。本项目与 DeepSeek（深度求索）、淘米公司无关。
