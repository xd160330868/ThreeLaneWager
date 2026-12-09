#include "TLWRules/TLWTurnEngine.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWRules/TLWEffectResolver.h"
#include "TLWRules/TLWMatchOutcome.h"
#include "TLWRules/TLWOpponentRuleHooks.h"
#include "TLWRules/TLWPlayValidator.h"

namespace TLW
{
	FTurnEngine::FTurnEngine(FCombatState& InState, IOpponentRuleHook* InRuleHook)
		: State(InState), RuleHook(InRuleHook)
	{
	}

	void FTurnEngine::SetRuleHook(IOpponentRuleHook* InRuleHook)
	{
		RuleHook = InRuleHook;
	}

	void FTurnEngine::StartMatch()
	{
		// 起手：玩家 4 张、对手 3 张（第 3 节）
		State.GetFaction(EFaction::Player).Hand.Reset();
		State.GetFaction(EFaction::Opponent).Hand.Reset();
		DrawCards(EFaction::Player, Rules::PlayerOpeningHand);
		DrawCards(EFaction::Opponent, Rules::OpponentOpeningHand);

		// 本场第一个玩家回合：起手 4 张顶替这一抽（第 4 节第 1 步）
		BeginTurnFor(EFaction::Player, false);
	}

	EPlayRejection FTurnEngine::TryPlayCard(EFaction Side, const FPlayRequest& Request)
	{
		const EPlayRejection Rejection = FPlayValidator::Validate(State, Side, Request);
		if (Rejection != EPlayRejection::None)
		{
			return Rejection;
		}

		FFactionState& Faction = State.GetFaction(Side);
		FCardInstance Played;
		if (!Faction.Hand.RemoveAt(Request.HandIndex, Played))
		{
			return EPlayRejection::CardNotInHand;
		}
		Faction.SpendEnergy(Played.Definition.Cost);

		if (Played.Definition.Type == ECardType::Minion)
		{
			Played.Lane = Request.Lane;
			State.GetBoard().Place(Side, Request.Lane, Played);
		}
		else
		{
			FEffectResolver::ResolveCardEffect(State, Side, Played.Definition, Request.Lane);
			// 法术结算完进弃牌堆，牌组因此可以无限循环
			Faction.Deck.Discard(Played);
		}

		return EPlayRejection::None;
	}

	FAttackPhaseResult FTurnEngine::EndTurn(EFaction Side)
	{
		FAttackPhaseResult AttackResult;
		if (State.GetResult() != EMatchResult::InProgress)
		{
			return AttackResult;
		}
		if (State.GetSideToAct() != Side || State.GetPhase() != EMatchPhase::MainPhase)
		{
			return AttackResult;
		}

		State.SetPhase(EMatchPhase::AttackPhase);
		AttackResult = PerformAttackPhase(Side);

		if (FMatchOutcome::ApplyIfDecided(State))
		{
			AttackResult.Result = State.GetResult();
			return AttackResult;
		}

		State.SetPhase(EMatchPhase::Cleanup);
		CleanupPhase();

		// 回合结束类效果（第 4 节第 6 步）：在清理之后、交给对方之前结算
		TriggerTurnEndEffects(Side);
		if (FMatchOutcome::ApplyIfDecided(State))
		{
			AttackResult.Result = State.GetResult();
			return AttackResult;
		}

		// 人格的「回合结束」规则在清理之后触发（第 4 节第 6 步、第 6.2 节）
		if (Side == EFaction::Opponent && RuleHook != nullptr)
		{
			RuleHook->OnOpponentTurnEnd(State, State.GetOpponentTurnCount());
			if (FMatchOutcome::ApplyIfDecided(State))
			{
				AttackResult.Result = State.GetResult();
				return AttackResult;
			}
		}

		BeginTurnFor(OppositeFaction(Side));
		AttackResult.Result = State.GetResult();
		return AttackResult;
	}

	int32 FTurnEngine::DrawCards(EFaction Side, int32 Count)
	{
		return State.GetFaction(Side).DrawCards(Count);
	}

	bool FTurnEngine::IsMatchFinished() const
	{
		return State.GetResult() != EMatchResult::InProgress;
	}

	void FTurnEngine::BeginTurnFor(EFaction Side, bool bDrawCard)
	{
		State.SetSideToAct(Side);
		State.SetPhase(EMatchPhase::TurnStart);

		if (Side == EFaction::Player)
		{
			State.IncrementTurnNumber();
		}
		else
		{
			State.IncrementOpponentTurnCount();
		}

		State.GetFaction(Side).BeginTurn(bDrawCard);

		// 新回合开始：己方场上非冲锋牌解除召唤失调（冲锋牌本来就没有）
		for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
		{
			if (FCardInstance* Card = State.GetBoard().GetCard(Side, static_cast<ELane>(LaneIndex)))
			{
				Card->bSummoningSick = false;
				Card->bHasAttackedThisTurn = false;
				Card->AttacksUsedThisTurn = 0;
			}
		}

		TriggerTurnStartEffects(Side);
		State.SetPhase(EMatchPhase::MainPhase);
	}

	void FTurnEngine::TriggerTurnStartEffects(EFaction Side)
	{
		TriggerEffects(Side, ETriggerKind::OwnerTurnStart);
	}

	void FTurnEngine::TriggerTurnEndEffects(EFaction Side)
	{
		TriggerEffects(Side, ETriggerKind::OwnerTurnEnd);
	}

	void FTurnEngine::TriggerEffects(EFaction Side, ETriggerKind TriggerKind)
	{
		// 第 4 节第 1 步「每回合开始类效果」：遍历己方场上、按配置结算
		for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
		{
			const ELane Lane = static_cast<ELane>(LaneIndex);
			FCardInstance* Card = State.GetBoard().GetCard(Side, Lane);
			if (Card == nullptr)
			{
				continue;
			}

			// 主效果（老字段）只在回合开始时按攻击加成处理，保持既有卡不变
			if (TriggerKind == ETriggerKind::OwnerTurnStart && Card->Definition.Trigger == ETriggerKind::OwnerTurnStart)
			{
				Card->AddAttack(Card->Definition.TriggerMagnitude);
			}

			// 附加效果：按各自的触发时机结算
			for (const FCardEffect& Effect : Card->Definition.ExtraEffects)
			{
				if (Effect.Trigger == TriggerKind)
				{
					FEffectResolver::ResolveEffect(State, Side, Effect, Lane);
				}
			}
		}
	}

	FAttackPhaseResult FTurnEngine::PerformAttackPhase(EFaction Side)
	{
		return FAttackResolver::ResolveAttackPhase(State, Side, RuleHook);
	}

	void FTurnEngine::CleanupPhase()
	{
		for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
		{
			const EFaction Side = (SideIndex == 0) ? EFaction::Player : EFaction::Opponent;
			for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
			{
				const ELane Lane = static_cast<ELane>(LaneIndex);
				const FCardInstance* Card = State.GetBoard().GetCard(Side, Lane);
				if (Card != nullptr && !Card->IsAlive())
				{
					State.GetFaction(Side).Deck.Discard(*Card);
					State.GetBoard().Remove(Side, Lane);
				}
			}
		}
	}

	void FTurnEngine::CheckMatchEnd()
	{
		// 唯一胜负判定在 FScale::GetWinner，统一由 FMatchOutcome 落库
		FMatchOutcome::ApplyIfDecided(State);
	}
}
