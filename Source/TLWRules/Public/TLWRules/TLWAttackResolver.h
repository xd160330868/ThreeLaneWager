#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;
	class IOpponentRuleHook;

	/** 一次攻击结算的记录，供测试与表现层回放。 */
	struct FAttackStep
	{
		ELane Lane = ELane::Left;
		int32 AttackerInstanceId = INDEX_NONE;
		int32 VictimInstanceId = INDEX_NONE;
		int32 ScalePush = 0;
		/** 该次攻击把对位打死（立即离场，不进 Cleanup 批次）——第 11 节第 1 条要断的就是这个 */
		bool bVictimDied = false;

		// —— 以下三项是给界面演出用的（规则判定不读它们）——

		/** 实际打出的攻击力 */
		int32 Damage = 0;

		/** 溢出（有对位时推动刻度的那部分） */
		int32 Overflow = 0;

		/** 攻击方 / 受击方的卡 Id（空路时 VictimCardId 为空） */
		FName AttackerCardId;
		FName VictimCardId;

		/** 攻方所在阵营（界面据此决定往哪边前冲） */
		EFaction AttackerSide = EFaction::Player;

		/** 受击方在这一次攻击之后的生命 / 护盾（界面立刻更新，不等整轮结算完） */
		int32 VictimHealthAfter = 0;
		int32 VictimShieldAfter = 0;

		/** 推秤之后刻度秤的真实读数（界面照这个显示，不要自己算） */
		int32 ScaleValueAfter = 0;

		/** 这一击之后，攻方本回合还剩几次攻击（界面立刻刷新 ●） */
		int32 AttackerAttacksRemainingAfter = 0;
	};

	struct FAttackPhaseResult
	{
		TArray<FAttackStep> Steps;
		int32 TotalScalePush = 0;
		EMatchResult Result = EMatchResult::InProgress;
	};

	/**
	 * 攻击阶段（第 4 节第 4 步、第 11 节第 1 条）：
	 * 左 → 中 → 右 依次攻击；对位有牌先扣护盾再扣生命，阵亡立即离场且不再攻击；
	 * 空路与溢出全额推动刻度秤。
	 */
	class TLWRULES_API FAttackResolver
	{
	public:
		/**
		 * 全场唯一推秤入口：空路 / 溢出在这里交给 FScale::Push，
		 * 并在推之前用 RuleHook->ModifyEmptyLaneScalePush 应用人格修正（第 6.3 节【抽成】）。
		 */
		static FAttackPhaseResult ResolveAttackPhase(FCombatState& State, EFaction AttackerSide, const IOpponentRuleHook* RuleHook = nullptr);
	};
}
