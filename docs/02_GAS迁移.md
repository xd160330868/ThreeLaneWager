# GAS 迁移计划与现状

> 2026-12-08 定调：**数值权威归 GAS**（用户明确选择「权威层」）。规则层不再自己存攻/血/盾，改为读写 AttributeSet；测试相应进入 UWorld。
> 影响面很大，所以分阶段做，每一阶段都保持「能编译 + 全绿」。

## 阶段表

| 阶段 | 内容 | 状态 |
|---|---|---|
| P1 | 新增 `TLWAbilities` 模块：`UTLWAbilitySystemComponent`、`UTLWCardAttributeSet`（Attack / Health / MaxHealth / Shield + IncomingDamage 元属性）、`ATLWCardActor`、`UTLWEffectLibrary`（运行时瞬态 GE）、UWorld 测试台 | **已完成** |
| P2 | 规则层接入 ASC：`FCardInstance` 的攻/血/盾下线，改走 `ICardStats` 端口；游戏里由 `FGasStatsFactory` 为每张上场卡生成 `ATLWCardActor` 并把属性读写送进 AttributeSet | **已完成** |
| P3 | 效果落成 GE 资产（已做）+ 用例迁到 GAS 数值（进行中：Day1.02 已迁，其余仍跑内存实现） | **进行中** |
| P4 | 刻度秤与能量进 GAS：`IResourcePool` / `IScaleState` 端口 + `UTLWSideAttributeSet` / `UTLWMatchAttributeSet`，GE 可直接改这两个值 | **已完成** |

## P2 落地内容：数值端口

规则层不能直接 include GAS（`TLWAbilities` 依赖 `TLWCore`，反过来会成环），所以中间放一个**端口**：

```
FCardInstance ──持有──▶ ICardStats（纯 C++ 接口，TLWCore）
                          ├─ FPlainCardStats     内存实现：规则测试 / AI 推演
                          └─ FGasCardStats       GAS 实现（TLWAbilities）：读写 ATLWCardActor 的 AttributeSet
```

- `ICardStats`：`GetAttack/GetHealth/GetShield/GetMaxHealth`、`ApplyDamage`（返回 `FDamageOutcome`：盾吸收 / 失血 / 溢出 / 阵亡）、`AddAttack`、`AddShield`。
- `ICardStatsFactory`：抽牌时造数值。`FGasStatsFactory(UWorld*)` 为每张卡 spawn `ATLWCardActor` 并返回 GAS 端口；工厂为空时 `FCardInstance` 自动回落到内存实现。
- 传导链：`ATLWGameModeBase`（世界就绪时建 `FGasStatsFactory`）→ `FSession::StartNewRun(..., StatsFactory)` → `FMatch::Setup(..., StatsFactory)` → `FCombatState::InitializeMatch(..., StatsFactory)` → `FDeck::StatsFactory` → `FCardInstance::ResetForPlay`。

效果同样走端口：`FDamageResolver` 只把 `ApplyDamage` 的结果翻译成自己的 `FDamageResult`；摸刀/铁壁/军旗的加攻加盾调 `AddAttack`/`AddShield`；赌棍的回合被动也调 `AddAttack`。**规则层没有任何一处再自己加减数值。**

**为什么不是「规则层直接持有 Actor」**：那会让 `TLWCore/TLWRules` 依赖 UObject，18 个纯 C++ 用例全部被迫进 UWorld，而规则逻辑（攻击顺序、溢出推秤、冲锋时机）本身不需要世界。端口方案下，**游戏里数值确实只在 GAS 里**（`GAS.02_StatsPort` 断言了读写都落到 AttributeSet），测试用同一接口的内存实现保持秒级反馈。若要连规则层也改成直接摸 Actor，说明一声，那是下一步的事。

## P4 落地内容：能量与刻度秤进 GAS

用户判断（2026-12-08）：**刻度秤与能量要进 GAS，这样 GE 就能直接修改它们**——大部分卡牌游戏都有这种机制。

| 端口（TLWCore） | 内存实现 | GAS 实现 | 属性集 |
|---|---|---|---|
| `IResourcePool`（能量：读/写/重置/消费） | `FPlainResourcePool` | `FGasResourcePool`（`ATLWSideActor`） | `UTLWSideAttributeSet`：`Energy` / `MaxEnergy` |
| `IScaleState`（刻度：读/写/推/胜负） | `FPlainScaleState` | `FGasScaleState`（`ATLWMatchActor`） | `UTLWMatchAttributeSet`：`TrustScale` |

- `FScale` 变成端口的薄壳，`FFactionState` 的能量改走 `Pool`；**规则层的调用写法基本没变**（`GetValue/Push/CanAfford/SpendEnergy/GetEnergy`）。
- 端值钳位也搬进属性集：`UTLWMatchAttributeSet::PreAttributeChange` 把刻度夹在 ±10，`UTLWSideAttributeSet` 把能量夹在 0…MaxEnergy——所以**即使 GE 直接加 99 格，也停在 −10**（`GAS.04` 有断言）。
- 工厂接口 `ICardStatsFactory` 改名 `IMatchValueFactory`，新增 `CreateResourcePool` / `CreateScaleState`；`FGasStatsFactory` 实现它们（缺世界时返回空，规则层自动回落内存实现）。

**必须记住的一点**：端口是 `TSharedPtr`，`FCombatState` 的默认拷贝是**浅拷贝**——AI 的 `PlanTurn` 一开始就在副本上把真实能量花掉了（`Day2.09` 直接红）。修法是新增 `FCombatState::MakeSimulationCopy()`：棋盘/手牌/牌库照抄，但能量、刻度、每张卡的数值都换成**内存快照**。任何"在副本上推演"的代码都必须用它，不能直接赋值拷贝。

## P3 进展

**GE 资产已落地**：`/Game/Data/Effects` 下三张资产

| 资产 | 修改的属性 | 说明 |
|---|---|---|
| `GE_Card_AttackBuff` | `Attack` | 磨刀 +2、军旗 +1 共用 |
| `GE_Card_Shield` | `Shield` | 铁壁 +3 |
| `GE_Card_Damage` | `IncomingDamage` | 陷阱 3、火油 4；先盾后血在属性集里结算 |

三张都用 **SetByCaller**（键 `Data.Magnitude`）承接数值，所以一张资产服务所有同类卡；数值由卡牌数据的 `Effect.Magnitude` 在运行时给。施加入口是 `UTLWEffectAssetLibrary`，资产缺失时自动退回运行时瞬态 GE（`UTLWEffectLibrary`），并在施加后**校验数值是否真的变化**，没变就退回瞬态路径——避免资产配置坏了导致伤害静默变成 0。

生成入口：`ThreeLaneWager.Editor.02_SeedEffects`（幂等：资产已存在且结构正确就跳过）。

**用例迁移（已完成 7 条）**：下列用例现在都在 UWorld 里用 `FGasStatsFactory` 造数值，断言一条没改，等于用真实 AttributeSet 重跑同一批规则：

| 用例 | 覆盖点 |
|---|---|
| `Day1.01_AttackOrder` | 左→中→右、阵亡立即离场、端值截断（断言 8 张卡都由工厂生成 Actor） |
| `Day1.02_DamageAndScale` | 先盾后血、溢出推秤 |
| `Day1.04_Charge` | 冲锋当回合可攻击 |
| `Day2.07_Pickaxe` | 【镐头】按「攻击+生命」取目标（读的是 AttributeSet） |
| `Day2.08_Cut` | 【抽成】空路推动量翻倍 |
| `Day2.09_AiDeterminism` | AI 决策可复现 |
| `Session.01_Integration` | 开局→出牌→AI 回合→胜负推进→灭灯整链（断言整轮确实生成过 Actor） |

仍跑 `FPlainCardStats` 的用例：`Day1.03`（只测刻度秤）、`Day1.05`（校验器只读手牌与路占用）、`Day1.06`（牌库/手牌计数）、`Day1.07_MatchSmoke`（冒烟）、`Day4.10/11`（灯与存档）。这些不依赖卡牌数值；需要时按同样方式加 `FGasStatsFactory` 即可。

## P1 落地内容

模块 `Source/TLWAbilities`（Runtime，依赖 Core / CoreUObject / Engine / GameplayAbilities / GameplayTags / GameplayTasks / TLWCore），已在 `.uproject` 与两个 `Target.cs` 登记。

| 类型 | 职责 |
|---|---|
| `UTLWAbilitySystemComponent` | 非 Pawn 拥有者（卡牌 Actor、阵营）也能 `InitAbilityActorInfo`；提供按属性直写基础值的入口 |
| `UTLWCardAttributeSet` | Attack / MaxHealth / Health / Shield；`IncomingDamage` 元属性在 `PostGameplayEffectExecute` 里按「先扣护盾、再扣生命」结算，生命归零打 `Card.State.Dead` 标签 |
| `ATLWCardActor` | 场上的一张卡（ASC + 属性集），`InitializeFromDefinition` 用数据表行写入初值 |
| `UTLWEffectLibrary` | 伤害 / 永久加攻 / 加护盾三种效果，构造瞬态 GE 施加（先不依赖资产） |

**GameplayTag 改成 C++ 原生注册**（`TLWCore/TLWGameplayTags.h`：`Card.Keyword.Charge`、`Card.State.Dead`）。理由：ini 字符串注册在命令行环境里实测失效（同一份 ini 里一个标签生效、另一个不生效），原生标签没有这个问题，也不需要额外配置文件。

**测试**：新增 `TLWWorldFixture.h`（临时 `UWorld`，进出自动清理）与 `ThreeLaneWager.GAS.01_CardAttributes`——在真实世界与真实 ASC 上验证：入场初值 1/6/护盾 2、3 点伤害打出「护盾 2 全吃 + 生命 −1」、加攻 +2、护盾可叠加回 3、致死伤害把生命夹到 0 并打上死亡标签、0 点伤害不产生结算。

## P3 踩过的坑

1. **`MakeOutgoingSpec(GE类)` 取的是类 CDO**：资产实例上配的 modifiers 会被忽略，施加后数值纹丝不动。必须用 `FGameplayEffectSpec Spec(资产实例, Context, Level)` 再 `ApplyGameplayEffectSpecToTarget`。
2. **GE 资产在启动时被资产注册表内存映射**，覆盖写会被拒（`SavePackage` 返回 false，日志里连写文件记录都没有）。种子工具因此做成幂等；要真正重生成，先删 `.uasset` 再跑。
3. `FNativeGameplayTag` 没有 `IsValid()`，要用 `.GetTag().IsValid()`；`SetSetByCallerMagnitude` 在 5.8 只有两参版本。

## P1 踩过的坑

1. **新模块必须有模块实现文件**：只写 Build.cs 和类，编辑器会报「游戏模块 XXX 加载后无法被成功初始化」并直接退出，表现为「0 个测试跑过」。
2. **GameplayTag 全局对象要导出**：`TLWCORE_API extern FNativeGameplayTag X;`，否则别的模块链接期 `LNK2001`。
3. `FGameplayEffectSpec` 在 5.8 没有 `GetModifiableGameplayEffect()`；瞬态 GE 用 `ApplyGameplayEffectToTarget(UGameplayEffect*, Target, Level, Context)` 这个重载。
4. 属性初始化要先写 `MaxHealth` 再写 `Health`，否则 `PreAttributeChange` 的钳位会按默认上限把生命压成 0。
