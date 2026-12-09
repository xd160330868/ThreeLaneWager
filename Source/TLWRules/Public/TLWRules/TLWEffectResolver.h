#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;
	struct FCardDefinition;
	struct FCardEffect;

	/**
	 * 法术 / 触发效果（第 5.2、5.3 节）：磨刀、铁壁、陷阱、赌一把、军旗、火油。
	 * 效果种类由 EEffectKind + EffectMagnitude 数据驱动，新增同类卡不改代码。
	 */
	class TLWRULES_API FEffectResolver
	{
	public:
		static bool ResolveCardEffect(FCombatState& State, EFaction CasterSide, const FCardDefinition& Definition, ELane TargetLane);

		/**
		 * 解析一条可配置效果：按 TargetKind 展开目标（自己那路 / 对位 / 全体 / 随机），
		 * 对每个目标应用 Kind。SourceLane 是效果来源所在的路（随从在场时就是它自己的路）。
		 */
		static bool ResolveEffect(FCombatState& State, EFaction CasterSide, const FCardEffect& Effect, ELane SourceLane);
		static void ApplyPermanentAttackBuff(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);
		/** 永久 +生命（同时提升上限） */
		static void ApplyHealthBuff(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);

		/** 治疗：恢复到不超过上限 */
		static void ApplyHeal(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);

		static void ApplyShield(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);
		static bool DrawCards(FCombatState& State, EFaction Side, int32 Count);
	};
}
