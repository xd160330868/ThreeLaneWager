# ThreeLaneWager

UE5 卡牌对决小游戏（岗位测试 · 题 01 双人对抗桌游）。

玩家与"庄家"在三路牌桌上连续对战三场，胜负由一根双向刻度秤判定，对手每场换一个身份（人格）与牌组。

## 玩法文档

- [docs/00_玩法设计.md](docs/00_玩法设计.md) —— 完整规则、卡表、人格、AI、验收标准
- [docs/01_模块拆解.md](docs/01_模块拆解.md) —— 设计到工程的模块映射、文件索引、测试落点、每日任务书

## 环境

- Unreal Engine **5.8**
- Windows x64，C++ 工程（Visual Studio 2022 工具链）

## 目录约定

工程根就是本仓库根：`Source/`、`Config/`、`Content/`、`ThreeLaneWager.uproject`。
工程按功能拆成 6 个 UE 模块（`TLWCore` / `TLWRules` / `TLWContent` / `TLWData` / `TLWGame` / `TLWTests`），依赖单向、编译期强制；模块划分与文件索引见 [docs/01_模块拆解.md](docs/01_模块拆解.md)。

## 构建

1. 用 UE 5.8 编辑器打开 `ThreeLaneWager.uproject`，首次提示编译模块时选择"是"。
2. 或在命令行：`UnrealBuildTool ThreeLaneWagerEditor Win64 Development -Project="<路径>/ThreeLaneWager.uproject"`

打包（Win64）：

```
RunUAT.bat BuildCookRun -project="<路径>/ThreeLaneWager.uproject" -noP4 -platform=Win64 ^
  -clientconfig=Development -cook -stage -pak -archive -archivedirectory="<输出目录>"
```

## 交付

- 源码：本仓库
- 可运行包体与 AI 会话归档：见仓库 **Releases**（tag `v1.0`）

## 约定

- 规则层为纯 C++、与 UI 解耦，每个规则点都需要对应的自动化测试。
- 卡牌 / 人格 / 奖励池全部数据表驱动，新增内容不改代码。
- 不引入第三方插件依赖。
