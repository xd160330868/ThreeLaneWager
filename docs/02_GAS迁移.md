# GAS 迁移计划与现状

> 2026-12-08 定调：**数值权威归 GAS**（用户明确选择「权威层」）。规则层不再自己存攻/血/盾，改为读写 AttributeSet；测试相应进入 UWorld。
> 影响面很大，所以分阶段做，每一阶段都保持「能编译 + 全绿」。

## 阶段表

| 阶段 | 内容 | 状态 |
|---|---|---|
| P1 | 新增 `TLWAbilities` 模块：`UTLWAbilitySystemComponent`、`UTLWCardAttributeSet`（Attack / Health / MaxHealth / Shield + IncomingDamage 元属性）、`ATLWCardActor`、`UTLWEffectLibrary`（运行时瞬态 GE）、UWorld 测试台 | **已完成** |
| P2 | 规则层接入 ASC：`FCardInstance` 的攻/血/盾下线，改走 `ICardStats` 端口；游戏里由 `FGasStatsFactory` 为每张上场卡生成 `ATLWCardActor` 并把属性读写送进 AttributeSet | **已完成** |
| P3 | 现有 18 个纯 C++ 用例迁到 UWorld；`FTLWCardTableRow::Effect` 落成真实 GE 资产 | 待做 |
| P4 | 刻度秤 / 能量是否也进 GAS（当前仍在 `FCombatState`）、界面直接读 ASC | 待定 |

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

## P1 踩过的坑

1. **新模块必须有模块实现文件**：只写 Build.cs 和类，编辑器会报「游戏模块 XXX 加载后无法被成功初始化」并直接退出，表现为「0 个测试跑过」。
2. **GameplayTag 全局对象要导出**：`TLWCORE_API extern FNativeGameplayTag X;`，否则别的模块链接期 `LNK2001`。
3. `FGameplayEffectSpec` 在 5.8 没有 `GetModifiableGameplayEffect()`；瞬态 GE 用 `ApplyGameplayEffectToTarget(UGameplayEffect*, Target, Level, Context)` 这个重载。
4. 属性初始化要先写 `MaxHealth` 再写 `Health`，否则 `PreAttributeChange` 的钳位会按默认上限把生命压成 0。
