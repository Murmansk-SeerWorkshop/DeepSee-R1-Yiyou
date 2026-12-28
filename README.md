# DeepSee R

![DeepSee R](docs/banner.jpg)

DeepSee R 看起来像 DeepSeek，连起来读是 Deep Seer，Seer 正是赛尔号的英文名。这里有两款给玩家提供禁选和出招建议的本地助手，以及给开发者的对战模拟器。

## 选一个模型

| 模型 | 参数 | FP16 权重 | 训练 | 对 R6 得分率 | 选人 / 对战中位耗时 | 适合谁 | Windows x64 |
|---|---:|---:|---|---:|---:|---|---|
| [R1-伊优](models/yiyou/README.md) | 405.5 万 | 7.79 MiB | 教师蒸馏 | 71.20% | 25.13 / 12.84 ms | 更看重响应速度 | [下载](https://github.com/twangrbag/DeepSee-R/releases/tag/yiyou-v1.1.1) |
| [R1-巴鲁斯](models/balusi/README.md) | 2,037.1 万 | 38.92 MiB | 直接训练 | 73.55% | 77.39 / 29.37 ms | 更看重对战表现 | [下载](https://github.com/twangrbag/DeepSee-R/releases/tag/balusi-v1.0.1) |

两包在同一台 Windows 11 电脑用 Ryzen 9 9950X3D 单线程回放同一组输入，计时从发出请求到收到建议。伊优的教师和巴鲁斯在训练后期都曾用 Fight Lab V7 R6 竞技档陪练，约占一成对局，陪练动作不进参数更新。表中各测 1,000 局，平局计半分，不能当作对陌生对手的胜率。

两款模型直接对打时，巴鲁斯在天梯阵和普通阵各打 500 局，得分率均为 54.6%，95% 区间约为上下 4 个百分点。胜平负见模型页。

## 怎么用

下载所选模型的 Windows 压缩包，完整解压到可写目录，再双击「启动助手.bat」。不用另装 Python。游戏未自动打开时请手动启动。助手读取本机游戏的战斗通信，只在本机给建议，操作由玩家完成。日志可能含对局信息，请勿公开。巴鲁斯 v1.0.1 已有玩家在 Windows 11 上用它打完两局真实对局；伊优 v1.1.1 尚未在真实游戏中验证。

实战监听需要管理员授权。Windows 11 可直接使用。Windows 10 22H2 和未更新的 Windows 11 缺少新版监听接口时，录制器会自动改用系统自带的备用方式。备用方式已在 Windows 10 22H2（19045.3803）和 Windows 11 24H2（26100.1）的虚拟机上测过，还没有在这两种系统上打过真实对局。第一次打开较慢，可能要等一分钟左右。

如果监听失败，请先检查 `logs/recorder-startup.log` 中是否有个人信息，删去个人信息后，再把这份日志的内容反馈到 GitHub。其他日志可能包含账号或对局内容，请勿上传整个 `logs` 目录，想发对局请用「导出对局」。

## 导出对局

打完几局后，小窗在「等你开局」和一局结束时会显示「导出对局」。点一下，本机的对局日志会清洗后打成一个 zip，放在解压目录的「导出」文件夹里。最多 20 MB，装不下时只留最近的局。

- **去掉的**：米米号、昵称、Windows 用户名、电脑名、本机路径和 IP。局号换成 1、2、3，时间换成从该局开始算的秒数。
- **留下的**：双方的精灵、技能、套装、称号、每回合操作和小窗给过的建议，还有胜负、包版本和 Windows 版本号。

小窗不会自动上传。愿意帮我们改进模型，就把 zip 拖进 [GitHub 新议题](https://github.com/twangrbag/DeepSee-R/issues/new)的输入框再提交，里面的「请先看.txt」写了步骤。提交后所有人都能下载，发来即表示同意我们用它改进模型和规则。不想发，直接删掉即可。

## R-Sim

[R-Sim](sim/README.md) 是给开发者的 C++ 对战模拟器，能在命令行按固定种子自动对战，照说明建好数据库就能跑。它基于 zhr 的 simulation-battle-system 改写，保留了上游提交历史。

[小窗与模型专用源码](assistant/README.md)供查阅，仓库不能直接启动助手。模型只认打包时的引擎，不能直接替换成 R-Sim 的版本。

感谢 [simulation-battle-system](https://github.com/deepdiver-997/simulation-battle-system) 的贡献者。助手引擎在该项目上大幅改写，沿用 [Apache-2.0](LICENSE)，模型权重也按 Apache-2.0 提供。详见 [NOTICE](NOTICE) 和[数据范围](ASSET_AUDIT.md)。本项目与 DeepSeek（深度求索）、淘米公司无关。
