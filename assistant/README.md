# 小窗与模型专用代码

这里是伊优 v1.5.0 和巴鲁斯 v1.5.0 两个包共用的源码，供对照和阅读。巴鲁斯 v1.0.1 用的是旧引擎，源码见 [balusi-v1.0.1 标签](https://github.com/twangrbag/DeepSeer/tree/balusi-v1.0.1/assistant)。模型专用引擎和 [DeepSeer-Sim](../sim/README.md) 版本不同，模型启动时会核验源码、编号表和动态库，不能直接互换。

| 目录 | 在发布包里的位置 | 作用 |
|---|---|---|
| [app](app/) | app/ | 小窗启动的 Python 进程，接收快照并返回建议 |
| [engine](engine/) | engine/ | 读取选人和对战快照，整理合法动作，生成窗口提示 |
| [model/see](model/see/) | 当前模型目录下的 see/ | NumPy 推理、特征编码、版本校验 |
| [model/engine](model/engine/) | 当前模型目录下的 engine/ | C++ 对战规则、技能和插件源码 |

发行包用根目录的 active 文件指向各自的模型目录。上表把这个目录统一记作 model，保留了 see 和 engine 的相对位置。模型文件、配招、编号表、配置库、原生库、解释器及小窗和录制器程序均由发行包提供。这里不含小窗和录制器的 C# 源码，也没有完整构建环境或可直接运行的入口。

从[系列首页](../README.md)选择完整压缩包。不要把一个包里的文件覆盖到另一个包。
