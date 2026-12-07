#include "Rules/Engine/TLWEffectResolver.h"
#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	bool FEffectResolver::ResolveCardEffect(FCombatState& State, EFaction CasterSide, const FCardDefinition& Definition, ELane TargetLane)
	{
		// TODO(第 1 天)
		return false;
	}

	void FEffectResolver::ApplyPermanentAttackBuff(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount)
	{
		// TODO(第 1 天)
	}

	void FEffectResolver::ApplyShield(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount)
	{
		// TODO(第 1 天)
	}

	bool FEffectResolver::DrawCards(FCombatState& State, EFaction Side, int32 Count)
	{
		// TODO(第 1 天)
		return false;
	}
}
