#include "TLWRules/TLWPlayValidator.h"

#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	EPlayRejection FPlayValidator::Validate(const FCombatState& State, EFaction Side, const FPlayRequest& Request)
	{
		// 优先级：阶段 → 归属 → 手牌下标 → 能量 → 路占用 → 目标合法（第 11 节第 5 条）
		if (State.GetResult() != EMatchResult::InProgress || State.GetPhase() == EMatchPhase::Finished)
		{
			return EPlayRejection::MatchFinished;
		}
		if (State.GetPhase() != EMatchPhase::MainPhase)
		{
			return EPlayRejection::NotMainPhase;
		}
		if (State.GetSideToAct() != Side)
		{
			return EPlayRejection::NotThatFactionTurn;
		}

		const FFactionState& Faction = State.GetFaction(Side);
		const FCardInstance* Card = Faction.Hand.GetAt(Request.HandIndex);
		// 手牌里用 IsPlayable：法术卡没有生命值，IsAlive 会把它误判成不可出
		if (Card == nullptr || !Card->IsPlayable())
		{
			return EPlayRejection::CardNotInHand;
		}

		const FCardDefinition& Definition = Card->Definition;
		if (!Faction.CanAfford(Definition.Cost))
		{
			return EPlayRejection::NotEnoughEnergy;
		}

		if (Definition.Type == ECardType::Minion)
		{
			return State.GetBoard().IsOccupied(Side, Request.Lane) ? EPlayRejection::LaneOccupied : EPlayRejection::None;
		}

		// 法术：按目标类型找合法目标
		// 按「需要玩家选目标的那条效果」找合法目标
		switch (Definition.GetRequiredTargetKind())
		{
		case ETargetKind::FriendlyMinion:
		{
			const FCardInstance* Target = State.GetBoard().GetCard(Side, Request.Lane);
			return (Target != nullptr && Target->IsAlive()) ? EPlayRejection::None : EPlayRejection::NoLegalTarget;
		}
		case ETargetKind::EnemyMinion:
		{
			const FCardInstance* Target = State.GetBoard().GetCard(OppositeFaction(Side), Request.Lane);
			return (Target != nullptr && Target->IsAlive()) ? EPlayRejection::None : EPlayRejection::NoLegalTarget;
		}
		default:
			return EPlayRejection::None;
		}
	}

	bool FPlayValidator::IsLegal(const FCombatState& State, EFaction Side, const FPlayRequest& Request)
	{
		return Validate(State, Side, Request) == EPlayRejection::None;
	}
}
