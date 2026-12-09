#include "TLWContent/TLWAiEvaluator.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWPlayValidator.h"

namespace TLW
{
	namespace
	{
		int32 EffectiveHealth(const FCardInstance& Card)
		{
			return FMath::Max(0, Card.GetHealth()) + FMath::Max(0, Card.GetShield());
		}

		int32 CheapestOtherCost(const FHand& Hand, int32 SkipHandIndex)
		{
			int32 Cheapest = MAX_int32;
			const TArray<FCardInstance>& Cards = Hand.GetCards();
			for (int32 Index = 0; Index < Cards.Num(); ++Index)
			{
				if (Index == SkipHandIndex)
				{
					continue;
				}
				Cheapest = FMath::Min(Cheapest, Cards[Index].Definition.Cost);
			}
			return Cheapest;
		}
	}

	TArray<FAiCandidate> FAiEvaluator::EnumerateCandidates(const FCombatState& State, EFaction AiSide)
	{
		TArray<FAiCandidate> Candidates;

		const FFactionState& Faction = State.GetFaction(AiSide);
		const TArray<FCardInstance>& Hand = Faction.Hand.GetCards();
		const EFaction EnemySide = OppositeFaction(AiSide);

		for (int32 HandIndex = 0; HandIndex < Hand.Num(); ++HandIndex)
		{
			const FCardInstance& Card = Hand[HandIndex];
			for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
			{
				const ELane Lane = static_cast<ELane>(LaneIndex);
				const FPlayRequest Request(HandIndex, Lane);
				if (!FPlayValidator::IsLegal(State, AiSide, Request))
				{
					continue;
				}

				const FCardDefinition& Definition = Card.Definition;
				const FCardInstance* EnemyCard = State.GetBoard().GetCard(EnemySide, Lane);
				const int32 EnemyHealth = (EnemyCard != nullptr) ? EffectiveHealth(*EnemyCard) : 0;

				FAiCandidate Candidate;
				Candidate.Request = Request;
				Candidate.bTargetsEmptyLane = (EnemyCard == nullptr);
				Candidate.EstimatedScalePush = EstimateScalePushForPlay(State, AiSide, Request);

				const FCardEffect* Primary = Definition.FindChosenTargetEffect();
				switch (Primary != nullptr ? Primary->Kind : EEffectKind::None)
				{
				case EEffectKind::DamageEnemyMinion:
					Candidate.EstimatedBlockedPush = FMath::Min(Primary->Magnitude, EnemyHealth);
					break;
				case EEffectKind::GrantShield:
					Candidate.EstimatedBlockedPush = Primary->Magnitude;
					break;
				default:
					Candidate.EstimatedBlockedPush = (EnemyCard != nullptr) ? FMath::Min(Definition.Attack, EnemyHealth) : 0;
					break;
				}

				const int32 RemainingEnergy = Faction.GetEnergy() - Definition.Cost;
				const int32 Cheapest = CheapestOtherCost(Faction.Hand, HandIndex);
				Candidate.WastedEnergy = (RemainingEnergy > 0 && RemainingEnergy < Cheapest) ? RemainingEnergy : 0;

				Candidates.Add(Candidate);
			}
		}

		return Candidates;
	}

	int32 FAiEvaluator::EstimateScalePushForPlay(const FCombatState& State, EFaction AiSide, const FPlayRequest& Request)
	{
		const TArray<FCardInstance>& Hand = State.GetFaction(AiSide).Hand.GetCards();
		if (!Hand.IsValidIndex(Request.HandIndex))
		{
			return 0;
		}

		const FCardDefinition& Definition = Hand[Request.HandIndex].Definition;
		const FCardInstance* EnemyCard = State.GetBoard().GetCard(OppositeFaction(AiSide), Request.Lane);
		const int32 EnemyHealth = (EnemyCard != nullptr) ? EffectiveHealth(*EnemyCard) : 0;

		const FCardEffect* Primary = Definition.FindChosenTargetEffect();
		switch (Primary != nullptr ? Primary->Kind : EEffectKind::None)
		{
		case EEffectKind::DamageEnemyMinion:
			return FMath::Max(0, Primary->Magnitude - EnemyHealth);
		case EEffectKind::BuffAttack:
			return Primary->Magnitude;
		case EEffectKind::GrantShield:
		case EEffectKind::DrawCards:
			return 0;
		default:
			break;
		}

		if (Definition.Type != ECardType::Minion)
		{
			return 0;
		}

		if (!Definition.HasEffect(EEffectKind::GrantCharge))
		{
			return 0;
		}

		if (EnemyCard == nullptr)
		{
			return Definition.Attack;
		}

		return FMath::Max(0, Definition.Attack - EnemyHealth);
	}

	float FAiEvaluator::ScoreCandidate(const FAiCandidate& Candidate, const FAiWeights& Weights)
	{
		return static_cast<float>(Candidate.EstimatedScalePush) * Weights.Aggression
			+ static_cast<float>(Candidate.EstimatedBlockedPush) * Weights.BlockPreference
			+ (Candidate.bTargetsEmptyLane ? 1.0f : 0.0f) * Weights.EmptyLanePreference * 2.0f
			- static_cast<float>(Candidate.WastedEnergy) * 0.5f;
	}
}
