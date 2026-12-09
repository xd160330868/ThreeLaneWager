# AGENTS.md — ThreeLaneWager 工程规范

> 单一句事实源（Single Source of Truth）：**[docs/00_玩法设计.md](docs/00_玩法设计.md)**（v1.1）。
> 规则改动先改文档再改代码；文档与代码冲突时以文档为准并同步修正代码。

## 工程

- Unreal Engine **5.8**，C++ 工程，仓库根即工程根（`ThreeLaneWager.uproject` 在根目录）。
- 规则层必须是纯 C++、不依赖 UMG / Slate / 蓝图，可被自动化测试直接驱动。
- 卡牌、人格、奖励池全部 DataTable 驱动：新增卡牌只加一行，不改代码。
- **不引入任何第三方插件依赖**（PaperZD / Wwise 等一律不用）——验收方要能干净克隆后直接编译打包。

## 工程结构

- 代码按功能拆成 6 个 UE 模块，详见 [docs/01_模块拆解.md](docs/01_模块拆解.md)：`TLWCore`（类型/状态/数据契约）← `TLWRules`（结算引擎）← `TLWContent`（人格·AI·轮回·奖励）← `TLWData`（DataTable 行）；`TLWGame` 是主游戏模块（装配），`TLWTests` 是自动化测试模块。
- 依赖只能单向，写在各自的 `*.Build.cs` 里；不得为了图方便在 Build.cs 里加反向依赖。
- 跨模块只能 include 对方的 `Public/` 头，用 `TLW<模块>/<头文件>.h` 前缀；跨模块类型/函数必须带导出宏 `TLW<模块>_API`。
- 规则侧（`TLWCore`/`TLWRules`）任何文件都不得 include `*.generated.h`、`Blueprint/`、`Components/`、`UMG`；需要反射的只有 `TLWData`。

## 验收

- 设计文档第 11 节的 12 条验收标准，每条都要有对应测试；提交前跑通。
- 三个容易漏的联动点：**开秤偏移**（第 3 节表）、**庄家"空场翻倍"翻的是刻度推动量而不是血量**（第 6.3 节）、**刻度到 ±10 即停、不越界**（第 11 节第 3 条）。

## 看图（截图评审）

会话模型不支持图片输入。需要"看一眼"截图（UMG 界面、编辑器画面）时，用本机 Ollama + `qwen3-vl:8b`：

```bash
curl -s --noproxy '*' http://127.0.0.1:11434/api/version   # 没响应就先跑 start-ollama.cmd
python "C:/Users/xd160/.dsh/skills/local-vision/scripts/vision.py" shot.png --ask "具体问题"
```

- 详细用法、实测能力与坑见 skill `local-vision`（新会话自动可见）。
- 只用于判断整体观感、重叠、对齐、配色；**精确间距/坐标/字号一律走 UE 控件树与 slot 几何 dump**，不要问模型。
- 单次约 15–20 秒，显存占用约 5.9GB，与编辑器同跑时注意争用（`ollama stop qwen3-vl:8b` 释放）。

## MCP 掉线自检

UE 编辑器每重启一次（每次 C++ 编译都会），MCP 会话全部作废，客户端会在下一次工具调用时报一次 "server dropped this MCP session"。**这不是故障，重试即可**。

先确认到底是哪种：

```bash
python "C:/Users/xd160/.dsh/tools/mcp-health.py"; echo exit=$?
```

- `exit=0` 且 printing tools=3 → 服务健康，刚才只是会话失效，直接重试原调用。
- `exit=2` → 编辑器没开或 MCP 服务没起，别浪费时间重试，先开编辑器。
- `exit=3` → 握手失败（协议/版本异常），需要重启 DSH Host。

## 版本控制

- 提交信息：`type(scope): 中文描述`。
- 不提交 `Binaries/ Intermediate/ Saved/ DerivedDataCache/` 与任何打包产物（打包产物走 GitHub Releases）。
- 大文件（>50MB）不得进仓；确需 LFS 时必须在首次提交前配置 `.gitattributes`。

## 交付

- 源码：GitHub 仓库 `xd160330868/ThreeLaneWager`。
- 可运行包体（Win64）与 AI 会话归档：Releases，tag `v1.0`。
- 里程碑按设计文档第 12 节执行，每天结束留下当天测试结果。
