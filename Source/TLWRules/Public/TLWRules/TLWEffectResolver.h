#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;
	struct FCardDefinition;

	/**
	 * 法术 / 触发效果（第 5.2、5.3 节）：磨刀、铁壁、陷阱、赌一把、军旗、火油。
	 * 效果种类由 EEffectKind + EffectMagnitude 数据驱动，新增同类卡不改代码。
	 */
	class TLWRULES_API FEffectResolver
	{
	public:
		static bool ResolveCardEffect(FCombatState& State, EFaction CasterSide, const FCardDefinition& Definition, ELane TargetLane);
		static void ApplyPermanentAttackBuff(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);
		static void ApplyShield(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount);
		static bool DrawCards(FCombatState& State, EFaction Side, int32 Count);
	};
}
