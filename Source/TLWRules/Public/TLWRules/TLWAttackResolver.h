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
