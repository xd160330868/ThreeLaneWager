#include "TLWRules/TLWEffectResolver.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWDamageResolver.h"
#include "TLWRules/TLWMatchOutcome.h"

namespace TLW
{
	bool FEffectResolver::ResolveCardEffect(FCombatState& State, EFaction CasterSide, const FCardDefinition& Definition, ELane TargetLane)
	{
		// 出牌时结算所有「立即生效」的效果（法术的出牌效果、随从的入场效果）
		bool bAnyApplied = false;
		for (const FCardEffect& Effect : Definition.Effects)
		{
			if (Effect.Trigger == ETriggerKind::None)
			{
				bAnyApplied |= ResolveEffect(State, CasterSide, Effect, TargetLane);
			}
		}
		return bAnyApplied;
	}

	bool FEffectResolver::ResolveEffect(FCombatState& State, EFaction CasterSide, const FCardEffect& Effect, ELane SourceLane)
	{
		if (Effect.Kind == EEffectKind::None)
		{
			return false;
		}

		// 抽取卡：目标是阵营而不是某张牌
		if (Effect.Kind == EEffectKind::DrawCards)
		{
			return DrawCards(State, CasterSide, Effect.Magnitude);
		}

		// 推秤：正数推向自己一侧，负数推向对面
		if (Effect.Kind == EEffectKind::PushScale)
		{
			if (Effect.Magnitude == 0)
			{
				return false;
			}
			const EFaction Pusher = (Effect.Magnitude > 0) ? CasterSide : OppositeFaction(CasterSide);
			State.GetScale().Push(Pusher, FMath::Abs(Effect.Magnitude));
			FMatchOutcome::ApplyIfDecided(State);
			return true;
		}

		// 其余效果都要落到具体某张牌上：先把目标路展开
		const EFaction EnemySide = OppositeFaction(CasterSide);
		TArray<ELane> Lanes;
		TArray<EFaction> Sides;

		auto AddLane = [&Lanes, &Sides](EFaction Side, ELane Lane)
		{
			Lanes.Add(Lane);
			Sides.Add(Side);
		};

		auto AddAllLanes = [&State, &AddLane](EFaction Side)
		{
			for (int32 Index = 0; Index < Rules::LaneCount; ++Index)
			{
				const ELane Lane = static_cast<ELane>(Index);
				if (State.GetBoard().GetCard(Side, Lane) != nullptr)
				{
					AddLane(Side, Lane);
				}
			}
		};

		switch (Effect.TargetKind)
		{
		case ETargetKind::SelfLane:
			AddLane(CasterSide, SourceLane);
			break;
		case ETargetKind::OpposingMinion:
			AddLane(EnemySide, SourceLane);
			break;
		case ETargetKind::FriendlyMinion:
			AddLane(CasterSide, SourceLane);
			break;
		case ETargetKind::EnemyMinion:
			AddLane(EnemySide, SourceLane);
			break;
		case ETargetKind::AllFriendlyMinions:
			AddAllLanes(CasterSide);
			break;
		case ETargetKind::AllEnemyMinions:
			AddAllLanes(EnemySide);
			break;
		case ETargetKind::RandomFriendlyMinion:
		case ETargetKind::RandomEnemyMinion:
		{
			// 确定性"随机"：用回合数与来源路做偏移，保证同种子可复现
			const EFaction Side = (Effect.TargetKind == ETargetKind::RandomFriendlyMinion) ? CasterSide : EnemySide;
			TArray<ELane> Candidates;
			for (int32 Index = 0; Index < Rules::LaneCount; ++Index)
			{
				const ELane Lane = static_cast<ELane>(Index);
				if (State.GetBoard().GetCard(Side, Lane) != nullptr)
				{
					Candidates.Add(Lane);
				}
			}
			if (Candidates.Num() > 0)
			{
				const int32 Pick = (State.GetTurnNumber() + static_cast<int32>(SourceLane)) % Candidates.Num();
				AddLane(Side, Candidates[Pick]);
			}
			break;
		}
		default:
			break;
		}

		bool bAnyApplied = false;
		for (int32 Index = 0; Index < Lanes.Num(); ++Index)
		{
			FCardInstance* Target = State.GetBoard().GetCard(Sides[Index], Lanes[Index]);
			if (Target == nullptr)
			{
				continue;
			}

			switch (Effect.Kind)
			{
			case EEffectKind::BuffAttack:
				Target->AddAttack(Effect.Magnitude);
				bAnyApplied = true;
				break;

			case EEffectKind::GrantShield:
				Target->AddShield(Effect.Magnitude);
				bAnyApplied = true;
				break;

			case EEffectKind::BuffHealth:
				Target->AddHealth(Effect.Magnitude);
				bAnyApplied = true;
				break;

			case EEffectKind::Heal:
				Target->Heal(Effect.Magnitude);
				bAnyApplied = true;
				break;

			case EEffectKind::GrantCharge:
				Target->bSummoningSick = false;
				Target->bHasAttackedThisTurn = false;
				bAnyApplied = true;
				break;

			case EEffectKind::DamageEnemyMinion:
			{
				if (!Target->IsAlive())
				{
					break;
				}
				const FDamageResult Damage = FDamageResolver::ApplyToCard(*Target, Effect.Magnitude);
				if (Damage.bLethal)
				{
					State.GetFaction(Sides[Index]).Deck.Discard(*Target);
					State.GetBoard().Remove(Sides[Index], Lanes[Index]);
				}
				bAnyApplied = true;
				break;
			}

			default:
				break;
			}
		}

		return bAnyApplied;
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