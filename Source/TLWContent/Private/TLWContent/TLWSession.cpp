#include "TLWContent/TLWSession.h"

#include "TLWContent/TLWAiPolicy.h"
#include "TLWContent/TLWOpponentRules.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardLibrary.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCardStats.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWMatch.h"
#include "TLWRules/TLWTurnEngine.h"

namespace TLW
{
	FSession::FSession() = default;

	FSession::~FSession() = default;

	bool FSession::StartNewRun(const FCardLibrary& InLibrary, int32 InSeed, IMatchValueFactory* InStatsFactory)
	{
		Library = &InLibrary;
		Seed = InSeed;
		StatsFactory = InStatsFactory;

		TArray<FName> StarterDeck;
		InLibrary.GetStarterDeck(StarterDeck);
		if (StarterDeck.Num() == 0)
		{
			return false;
		}

		RunState = MakeUnique<FRunState>();
		RunState->StartNewRun(InSeed, StarterDeck);
		return StartCurrentMatch();
	}

	bool FSession::StartNewRunWithDeck(const FCardLibrary& InLibrary, int32 InSeed, const TArray<FName>& InDeck, IMatchValueFactory* InStatsFactory)
	{
		if (InDeck.Num() == 0)
		{
			return StartNewRun(InLibrary, InSeed, InStatsFactory);
		}

		Library = &InLibrary;
		Seed = InSeed;
		StatsFactory = InStatsFactory;

		RunState = MakeUnique<FRunState>();
		RunState->StartNewRun(InSeed, InDeck);
		return StartCurrentMatch();
	}

	bool FSession::RestoreFromSaveData(const FCardLibrary& InLibrary, const FRunSaveData& Data, IMatchValueFactory* InStatsFactory)
	{
		Library = &InLibrary;
		StatsFactory = InStatsFactory;
		Seed = Data.Seed;

		RunState = MakeUnique<FRunState>();
		if (!RunState->RestoreFromSaveData(Data))
		{
			RunState.Reset();
			return false;
		}

		// 存档里的战斗种子优先：它就是当初开出这副手牌的那个种子
		return StartCurrentMatch(Data.BattleSeed);
	}

void FSession::GrantRewardsIfWon()
{
	if (RunState == nullptr || Library == nullptr)
	{
		return;
	}

	TArray<FName> RewardPool;
	Library->GetRewardPool(RewardPool);
	if (RewardPool.Num() == 0)
	{
		return;
	}

	// 奖励组成来自对手数据；备选用各自场次的种子，读档重进也是同一组
	RunState->GrantPostMatchRewards(CurrentOpponent.Rewards, RewardPool, Rules::MakeMatchSeed(Seed, RunState->GetMatchIndex()));
}

int32 FSession::GetPendingRewardCount() const
{
	return RunState != nullptr ? RunState->GetPendingRewardCount() : 0;
}

ERewardKind FSession::GetPendingRewardKind(int32 ItemIndex) const
{
	return RunState != nullptr ? RunState->GetPendingRewardKind(ItemIndex) : ERewardKind::AddCard;
}

bool FSession::IsPendingRewardUsed(int32 ItemIndex) const
{
	return RunState == nullptr || RunState->IsPendingRewardUsed(ItemIndex);
}

void FSession::ClosePendingRewards()
{
	if (RunState != nullptr)
	{
		RunState->ClosePendingRewards();
	}
}

int32 FSession::GetAddOfferIndexForItem(int32 ItemIndex) const
{
	return RunState != nullptr ? RunState->GetAddOfferIndexForItem(ItemIndex) : INDEX_NONE;
}

bool FSession::HasPendingRewards() const
{
	return RunState != nullptr && RunState->HasPendingRewards();
}

int32 FSession::GetAddRewardsRemaining() const
{
	return RunState != nullptr ? RunState->GetAddRewardsRemaining() : 0;
}

int32 FSession::GetRemoveRewardsRemaining() const
{
	return RunState != nullptr ? RunState->GetRemoveRewardsRemaining() : 0;
}

void FSession::GetAddRewardOffer(int32 OfferIndex, TArray<FName>& OutCards) const
{
	OutCards.Reset();
	if (RunState != nullptr)
	{
		RunState->GetAddRewardOffer(OfferIndex, OutCards);
	}
}

bool FSession::IsAddRewardUsed(int32 OfferIndex) const
{
	return RunState == nullptr || RunState->IsAddRewardUsed(OfferIndex);
}

bool FSession::TakeAddReward(int32 OfferIndex, int32 ChoiceIndex)
{
	return RunState != nullptr && RunState->TakeAddReward(OfferIndex, ChoiceIndex);
}

bool FSession::TakeRemoveReward(int32 DeckIndex)
{
	return RunState != nullptr && RunState->TakeRemoveReward(DeckIndex);
}

const TArray<FName>* FSession::GetRunDeck() const
{
	return RunState != nullptr ? &RunState->GetPlayerDeck() : nullptr;
}

	int32 FSession::GetSeed() const
	{
		return Seed;
	}

	int32 FSession::GetMatchSeed() const
	{
		if (!RunState.IsValid())
		{
			return Seed;
		}
		return Rules::MakeMatchSeed(Seed, RunState->GetMatchIndex());
	}

	EBattlePhase FSession::GetBattlePhase() const
	{
		if (IsMatchActive())
		{
			return EBattlePhase::InBattle;
		}
		if (HasPendingRewards())
		{
			return EBattlePhase::ChoosingReward;
		}
		if (Match.IsValid() && Match->IsFinished() && !bSettledForCurrentMatch)
		{
			return EBattlePhase::ChoosingReward;
		}
		return EBattlePhase::BattleFinished;
	}

	bool FSession::StartCurrentMatch(int32 BattleSeedOverride)
	{
		if (Library == nullptr || RunState == nullptr)
		{
			return false;
		}

		TArray<FName> Order;
		Library->GetOpponentOrder(Order);
		const int32 MatchIndex = RunState->GetMatchIndex();
		if (!Order.IsValidIndex(MatchIndex))
		{
			return false;
		}

		if (!Library->FindOpponentProfile(Order[MatchIndex], CurrentOpponent))
		{
			return false;
		}

		Match = MakeUnique<FMatch>();
		bSettledForCurrentMatch = false;

		// 每场的种子略有偏移；读档时用存档里的原值，抽牌堆才会一致
		const int32 MatchSeed = (BattleSeedOverride != 0) ? BattleSeedOverride : Rules::MakeMatchSeed(Seed, MatchIndex);
		return Match->Setup(
			CurrentOpponent,
			*Library,
			RunState->GetPlayerDeck(),
			MatchSeed,
			CreateOpponentRuleHook(CurrentOpponent.Rule),
			StatsFactory);
	}

	bool FSession::IsMatchActive() const
	{
		return Match.IsValid() && !Match->IsFinished();
	}

	bool FSession::IsRunOver() const
	{
		return RunState.IsValid() && RunState->IsRunOver();
	}

	bool FSession::IsRunCleared() const
	{
		return RunState.IsValid() && RunState->IsRunCleared();
	}

	FMatch* FSession::GetMatch() { return Match.Get(); }

	FRunState* FSession::GetRunState() { return RunState.Get(); }

	const FOpponentProfile* FSession::GetCurrentOpponent() const
	{
		return (Library != nullptr) ? &CurrentOpponent : nullptr;
	}

	EPlayRejection FSession::PlayCard(int32 HandIndex, ELane Lane)
	{
		if (!IsMatchActive())
		{
			return EPlayRejection::MatchFinished;
		}
		return Match->GetTurnEngine().TryPlayCard(EFaction::Player, FPlayRequest(HandIndex, Lane));
	}

	FTLWTurnSequence FSession::EndPlayerTurn()
	{
		FTLWTurnSequence Sequence;
		if (!IsMatchActive())
		{
			return Sequence;
		}

		const int32 HandBefore = Match->GetState().GetFaction(EFaction::Player).Hand.Num();

		Sequence.PlayerAttack = Match->GetTurnEngine().EndTurn(EFaction::Player);
		if (Match->IsFinished())
		{
			Sequence.bMatchFinished = true;
			Sequence.Result = Match->GetResult();
			return Sequence;
		}

		RunOpponentTurn(Sequence);

		const FCombatState& StateAfter = Match->GetState();
		// 新回合每格可攻击次数（召唤失调或已打光的记 0）
	Sequence.PlayerAttackDotsAfter.Reset();
	for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
	{
		const FCardInstance* Card = StateAfter.GetBoard().GetCard(EFaction::Player, static_cast<ELane>(LaneIndex));
		Sequence.PlayerAttackDotsAfter.Add((Card != nullptr && Card->CanAttackNow())
			? FMath::Max(0, Card->AttacksPerTurn - Card->AttacksUsedThisTurn)
			: 0);
	}

	Sequence.PlayerDrawnCards = StateAfter.GetFaction(EFaction::Player).Hand.Num() - HandBefore;
		Sequence.PlayerEnergyAfter = StateAfter.GetFaction(EFaction::Player).GetEnergy();
		Sequence.PlayerTurnNumberAfter = StateAfter.GetTurnNumber();
		Sequence.bMatchFinished = Match->IsFinished();
		Sequence.Result = Match->GetResult();
		return Sequence;
	}

	void FSession::RunOpponentTurn(FTLWTurnSequence& InOutSequence)
	{
		while (IsMatchActive() && Match->GetState().GetSideToAct() == EFaction::Opponent)
		{
			// 对手把能量用尽（或无可出）后结束回合
			FPlayRequest Play;
			if (FAiPolicy::ChoosePlay(Match->GetState(), EFaction::Opponent, CurrentOpponent.AiWeights, Play))
			{
				// 出牌前把这张牌记下来（出牌后它就不在手牌里了）
				const FCardInstance* HandCard = Match->GetState().GetFaction(EFaction::Opponent).Hand.GetAt(Play.HandIndex);
				FTLWOpponentPlay Record;
				if (HandCard != nullptr)
				{
					Record.CardId = HandCard->Definition.Id;
					Record.DisplayName = HandCard->Definition.DisplayName;
					Record.Lane = Play.Lane;
					Record.Cost = HandCard->Definition.Cost;
					Record.bWasMinion = HandCard->Definition.Type == ECardType::Minion;
					Record.Attack = HandCard->Definition.Attack;
					Record.Health = HandCard->Definition.Health;
					Record.Shield = HandCard->Definition.Shield;
					Record.Description = HandCard->Definition.RulesText;
				}

				if (Match->GetTurnEngine().TryPlayCard(EFaction::Opponent, Play) == EPlayRejection::None)
				{
					InOutSequence.OpponentPlays.Add(Record);
					continue;
				}
			}

			InOutSequence.OpponentAttack = Match->GetTurnEngine().EndTurn(EFaction::Opponent);
			break;
		}
	}

	bool FSession::SettleMatchIfFinished()
	{
		if (!Match.IsValid() || !Match->IsFinished() || bSettledForCurrentMatch || RunState == nullptr)
		{
			return false;
		}

		bSettledForCurrentMatch = true;
		RunState->AddTurns(Match->GetState().GetTurnNumber());

		if (Match->GetResult() == EMatchResult::PlayerWon)
		{
			const bool bHasNext = RunState->RegisterMatchWin();

			// 还有下一场 → 发战后奖励（2 次三选一加牌 + 1 次删牌）
			if (bHasNext)
			{
				GrantRewardsIfWon();
			}

			return bHasNext || !RunState->IsRunCleared();
		}

		RunState->RegisterMatchLoss();
		return !RunState->IsRunOver();
	}
}