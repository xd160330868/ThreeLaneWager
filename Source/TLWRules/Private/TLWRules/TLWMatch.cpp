#include "TLWRules/TLWMatch.h"

#include "TLWCore/TLWCardLibrary.h"
#include "TLWCore/TLWCardStats.h"
#include "TLWCore/TLWOpponentProfile.h"
#include "TLWRules/TLWOpponentRuleHooks.h"

namespace TLW
{
	namespace
	{
		bool BuildDeckFromIds(const FCardLibrary& Library, const TArray<FName>& CardIds, TArray<FCardDefinition>& OutDefinition)
		{
			OutDefinition.Reset();
			for (const FName& CardId : CardIds)
			{
				const FCardDefinition* Definition = Library.FindCard(CardId);
				if (Definition == nullptr)
				{
					return false;
				}
				OutDefinition.Add(*Definition);
			}
			return true;
		}
	}

	FMatch::FMatch() : Engine(State, nullptr) {}

	FMatch::~FMatch() = default;

	bool FMatch::Setup(
		const FOpponentProfile& Profile,
		const FCardLibrary& InLibrary,
		const TArray<FName>& PlayerDeckCardIds,
		int32 Seed,
		TUniquePtr<IOpponentRuleHook> InRuleHook,
		IMatchValueFactory* StatsFactory)
	{
		TArray<FCardDefinition> PlayerDeck;
		TArray<FCardDefinition> OpponentDeck;
		if (!BuildDeckFromIds(InLibrary, PlayerDeckCardIds, PlayerDeck))
		{
			return false;
		}
		if (!BuildDeckFromIds(InLibrary, Profile.DeckCardIds, OpponentDeck))
		{
			return false;
		}

		RuleHook = MoveTemp(InRuleHook);
		Engine.SetRuleHook(RuleHook.Get());

		State.SetOpponentRule(Profile.Rule);
		State.InitializeMatch(
			Profile.OpeningScale,
			PlayerDeck,
			Rules::PlayerMaxEnergy,
			OpponentDeck,
			Profile.EnergyPerTurn,
			Seed,
			StatsFactory);

		Engine.StartMatch();
		return true;
	}

	FCombatState& FMatch::GetState() { return State; }
	const FCombatState& FMatch::GetState() const { return State; }
	FTurnEngine& FMatch::GetTurnEngine() { return Engine; }
	EMatchResult FMatch::GetResult() const { return State.GetResult(); }
	bool FMatch::IsFinished() const { return State.GetResult() != EMatchResult::InProgress; }
}
