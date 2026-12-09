#pragma once

#include "CoreMinimal.h"
#include "TLWCardTableTypes.generated.h"

/** 卡只有两类（第 5.1 节）：能上场战斗的随从、施加一次效果的法术。 */
UENUM(BlueprintType)
enum class ETLWCardCategory : uint8
{
	Minion UMETA(DisplayName = "随从"),
	Spell  UMETA(DisplayName = "法术"),
};

/** 法术的效果种类（第 5.2 / 5.3 节的法术卡）。 */
UENUM(BlueprintType)
enum class ETLWCardEffectKind : uint8
{
	None              UMETA(DisplayName = "无"),
	BuffAttack        UMETA(DisplayName = "永久攻击 +N"),
	GrantShield       UMETA(DisplayName = "获得护盾 N"),
	DamageEnemyMinion UMETA(DisplayName = "对敌方一张牌造成 N 伤害"),
	DrawCards         UMETA(DisplayName = "抽 N 张"),
	BuffHealth        UMETA(DisplayName = "永久生命 +N（同时提升上限）"),
	Heal              UMETA(DisplayName = "治疗 N（不超过上限）"),
	PushScale         UMETA(DisplayName = "推秤 N（正数推向自己，负数推向对面）"),
	GrantCharge       UMETA(DisplayName = "目标获得冲锋"),
};

/**
 * 效果的目标范围。
 * 前缀 Chosen* = 由玩家指定（只有法术卡能用）；
 * 其余 = 自动目标（随从卡出场时必须用这些）。
 */
UENUM(BlueprintType)
enum class ETLWEffectTargetScope : uint8
{
	None                  UMETA(DisplayName = "无目标（自己）"),

	// —— 玩家指定 ——
	ChosenFriendlyMinion  UMETA(DisplayName = "玩家选：己方一张牌"),
	ChosenEnemyMinion     UMETA(DisplayName = "玩家选：敌方一张牌"),

	// —— 自动 ——
	SelfLane              UMETA(DisplayName = "自动：自己所在的路"),
	OpposingMinion        UMETA(DisplayName = "自动：自己的对位"),
	AllFriendlyMinions    UMETA(DisplayName = "自动：己方全部牌"),
	AllEnemyMinions       UMETA(DisplayName = "自动：敌方全部牌"),
	RandomFriendlyMinion  UMETA(DisplayName = "自动：己方随机一张"),
	RandomEnemyMinion     UMETA(DisplayName = "自动：敌方随机一张"),
};

/** 目标范围是否需要玩家指定 */
inline bool RequiresPlayerChoice(ETLWEffectTargetScope Scope)
{
	return Scope == ETLWEffectTargetScope::ChosenFriendlyMinion || Scope == ETLWEffectTargetScope::ChosenEnemyMinion;
}

/** 效果触发时机（目前只有"己方回合开始"） */
UENUM(BlueprintType)
enum class ETLWCardTrigger : uint8
{
	None            UMETA(DisplayName = "立即生效"),
	OwnerTurnStart  UMETA(DisplayName = "己方回合开始"),
	OwnerTurnEnd    UMETA(DisplayName = "己方回合结束"),
};

/** 随从卡专属数值：攻击 / 生命 / 护盾。 */
USTRUCT(BlueprintType)
struct TLWDATA_API FTLWMinionStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	int32 Attack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	int32 Health = 0;

	/** 关键字「护盾 N」的数值，0 表示没有护盾（第 5.1 节） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	int32 Shield = 0;

	/** 一回合能攻击几次；默认 1，改成 2 就是「一回合两次」 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	int32 AttacksPerTurn = 1;
};

/**
 * 一个效果的结构化描述，是「单次效果」的最小实现单位。
 *
 * 两类卡都拥有它，差别只在目标：
 * - 法术卡：出牌时由玩家指定目标（TargetScope = Chosen*），或本身无目标；
 * - 随从卡：出场时自动结算（Trigger = None）或作为场上被动（Trigger = OwnerTurnStart），
 *   目标必须自洽——用自动范围（SelfLane / OpposingMinion / All* / Random*），
 *   不允许 Chosen*（那张卡上场时玩家没有选目标的机会）。
 */
USTRUCT(BlueprintType)
struct TLWDATA_API FTLWCardEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	ETLWCardEffectKind Kind = ETLWCardEffectKind::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	int32 Magnitude = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	ETLWEffectTargetScope TargetScope = ETLWEffectTargetScope::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	ETLWCardTrigger Trigger = ETLWCardTrigger::None;

	bool IsEmpty() const
	{
		return Kind == ETLWCardEffectKind::None && Trigger == ETLWCardTrigger::None;
	}
};
