#include "TLWRules/TLWEffectResolver.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWDamageResolver.h"

namespace TLW
{
	bool FEffectResolver::ResolveCardEffect(FCombatState& State, EFaction CasterSide, const FCardDefinition& Definition, ELane TargetLane)
	{
		switch (Definition.Effect)
		{
		case EEffectKind::BuffAttack:
			ApplyPermanentAttackBuff(State, CasterSide, TargetLane, Definition.EffectMagnitude);
			return true;

		case EEffectKind::GrantShield:
			ApplyShield(State, CasterSide, TargetLane, Definition.EffectMagnitude);
			return true;

		case EEffectKind::DamageEnemyMinion:
		{
			const EFaction EnemySide = OppositeFaction(CasterSide);
			FCardInstance* Target = State.GetBoard().GetCard(EnemySide, TargetLane);
			if (Target == nullptr || !Target->IsAlive())
			{
				return false;
			}

			const FDamageResult Damage = FDamageResolver::ApplyToCard(*Target, Definition.EffectMagnitude);
			if (Damage.bLethal)
			{
				// 被法术打死的随从同样进弃牌堆
				State.GetFaction(EnemySide).Deck.Discard(*Target);
				State.GetBoard().Remove(EnemySide, TargetLane);
			}
			return true;
		}

		case EEffectKind::DrawCards:
			return DrawCards(State, CasterSide, Definition.EffectMagnitude);

		case EEffectKind::None:
		default:
			return false;
		}
	}

	void FEffectResolver::ApplyPermanentAttackBuff(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount)
	{
		if (FCardInstance* Target = State.GetBoard().GetCard(Side, TargetLane))
		{
			Target->AddAttack(Amount);
		}
	}

	void FEffectResolver::ApplyShield(FCombatState& State, EFaction Side, ELane TargetLane, int32 Amount)
	{
		// 护盾可叠加（第 5.1 节）
		if (FCardInstance* Target = State.GetBoard().GetCard(Side, TargetLane))
		{
			Target->AddShield(Amount);
		}
	}

	bool FEffectResolver::DrawCards(FCombatState& State, EFaction Side, int32 Count)
	{
		if (Count <= 0)
		{
			return false;
		}
		return State.GetFaction(Side).DrawCards(Count) == Count;
	}
}
