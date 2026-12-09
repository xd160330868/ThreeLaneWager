#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesConstants.h"

namespace TLW
{
	/** 对局双方。玩家推 +，对手推 −（第 2 节：秤）。 */
	enum class EFaction : uint8
	{
		Player = 0,
		Opponent = 1
	};

	/** 三条路的枚举顺序即攻击结算顺序（第 4 节第 4 步：左 → 中 → 右）。 */
	enum class ELane : uint8
	{
		Left = 0,
		Middle = 1,
		Right = 2
	};

	/** 一场对局所处的阶段。 */
	enum class EMatchPhase : uint8
	{
		NotStarted,
		TurnStart,
		MainPhase,
		AttackPhase,
		Cleanup,
		Finished
	};

	/** 单场胜负。刻度到 ±10 立即停止（第 4 节：胜负）。 */
	enum class EMatchResult : uint8
	{
		InProgress,
		PlayerWon,
		OpponentWon
	};

	enum class ECardType : uint8
	{
		Minion,
		Spell
	};

	/** 卡牌效果种类（第 5.2 节的效果说明列）。 */
	enum class EEffectKind : uint8
	{
		None,
		BuffAttack,        // 磨刀 / 军旗：永久攻击 +N
		GrantShield,       // 铁壁：护盾 +N
		DamageEnemyMinion, // 陷阱 / 火油：对敌方一张牌造成 N 伤害
		DrawCards,         // 赌一把：抽 N 张
		BuffHealth,        // 护心甲：永久生命 +N（同时提升生命上限）
		Heal,              // 医疗：把生命恢复到不超过上限（N 为上限增量）
		PushScale,         // 推秤 N：正数推向自己一侧，负数推向对面
		GrantCharge        // 让目标获得冲锋（清掉召唤失调）
	};

	/**
	 * 场上卡的被动触发时机（第 4 节第 1 步「每回合开始类效果触发」、第 5.2 节赌棍）。
	 * 与 EEffectKind 分开：出牌时的效果与挂在场上的持续效果不是同一件事。
	 */
	enum class ETriggerKind : uint8
	{
		None,
		OwnerTurnStart,  // 己方回合开始时触发（赌棍：攻击 +N，永久）
		OwnerTurnEnd     // 己方回合结束时触发（例如：让己方所有随从获得冲锋）
	};

	/**
	 * 效果的取目标方式。
	 * 前半是「玩家指定」（只有法术卡能这么用），后半是「自动选目标」
	 * （随从卡出场时无法让玩家选目标，必须自带目标规则或在范围内随机）。
	 */
	enum class ETargetKind : uint8
	{
		// —— 玩家指定 ——
		None,
		FriendlyMinion,
		EnemyMinion,
		// —— 自动选 ——
		SelfLane,
		OpposingMinion,
		AllFriendlyMinions,
		AllEnemyMinions,
		RandomFriendlyMinion,
		RandomEnemyMinion
	};

	/** 该目标方式是否需要玩家指定（只有法术卡允许） */
	inline bool RequiresPlayerChoice(ETargetKind Kind)
	{
		return Kind == ETargetKind::FriendlyMinion || Kind == ETargetKind::EnemyMinion;
	}

	/** 人格专属规则（第 6 节）。 */
	enum class EOpponentRule : uint8
	{
		None,     // 账房先生：无
		Pickaxe,  // 屠夫【镐头】
		Cut       // 庄家【抽成】
	};

	/** 出牌被拒绝的原因，用于测试断言与界面提示（第 11 节第 5 条）。 */
	enum class EPlayRejection : uint8
	{
		None,
		NotMainPhase,
		NotThatFactionTurn,
		CardNotInHand,
		NotEnoughEnergy,
		LaneOccupied,
		HandFull,
		NoLegalTarget,
		MatchFinished
	};

	/** 对位阵营：玩家的对面是对手，反之亦然。 */
	inline EFaction OppositeFaction(EFaction Side)
	{
		return (Side == EFaction::Player) ? EFaction::Opponent : EFaction::Player;
	}

	/** 一次出牌请求：手牌下标 + 目标路（生物=落点路，法术=目标路）。 */
	struct FPlayRequest
	{
		int32 HandIndex = INDEX_NONE;
		ELane Lane = ELane::Left;

		FPlayRequest() = default;
		FPlayRequest(int32 InHandIndex, ELane InLane) : HandIndex(InHandIndex), Lane(InLane) {}
	};
}
