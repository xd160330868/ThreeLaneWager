#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	void FCombatState::InitializeMatch(
		int32 OpeningScale,
		const TArray<FCardDefinition>& PlayerDeck,
		int32 InPlayerMaxEnergy,
		const TArray<FCardDefinition>& OpponentDeck,
		int32 InOpponentMaxEnergy,
		int32 InSeed,
		ICardStatsFactory* StatsFactory)
	{
		Board.Reset();
		Scale.SetValue(OpeningScale);

		Factions[0].Initialize(EFaction::Player, InPlayerMaxEnergy, PlayerDeck, InSeed);
		Factions[1].Initialize(EFaction::Opponent, InOpponentMaxEnergy, OpponentDeck, InSeed);

		Factions[0].Deck.StatsFactory = StatsFactory;
		Factions[1].Deck.StatsFactory = StatsFactory;

		Phase = EMatchPhase::NotStarted;
		Result = EMatchResult::InProgress;
		SideToAct = EFaction::Player;
		TurnNumber = 0;
		OpponentTurnCount = 0;
		Seed = InSeed;
	}

	FBoard& FCombatState::GetBoard() { return Board; }
	const FBoard& FCombatState::GetBoard() const { return Board; }
	FScale& FCombatState::GetScale() { return Scale; }
	const FScale& FCombatState::GetScale() const { return Scale; }

	FFactionState& FCombatState::GetFaction(EFaction Side)
	{
		return Factions[Side == EFaction::Player ? 0 : 1];
	}

	const FFactionState& FCombatState::GetFaction(EFaction Side) const
	{
		return Factions[Side == EFaction::Player ? 0 : 1];
	}

	EFaction FCombatState::GetSideToAct() const { return SideToAct; }
	void FCombatState::SetSideToAct(EFaction InSide) { SideToAct = InSide; }
	EMatchPhase FCombatState::GetPhase() const { return Phase; }
	void FCombatState::SetPhase(EMatchPhase InPhase) { Phase = InPhase; }
	EMatchResult FCombatState::GetResult() const { return Result; }
	void FCombatState::SetResult(EMatchResult InResult) { Result = InResult; }
	int32 FCombatState::GetTurnNumber() const { return TurnNumber; }
	void FCombatState::IncrementTurnNumber() { ++TurnNumber; }
	int32 FCombatState::GetOpponentTurnCount() const { return OpponentTurnCount; }
	void FCombatState::IncrementOpponentTurnCount() { ++OpponentTurnCount; }
	EOpponentRule FCombatState::GetOpponentRule() const { return OpponentRule; }
	void FCombatState::SetOpponentRule(EOpponentRule InRule) { OpponentRule = InRule; }
	int32 FCombatState::GetSeed() const { return Seed; }

	void FCombatState::Reset()
	{
		Board.Reset();
		Scale.SetValue(0);
		Factions[0].Reset();
		Factions[1].Reset();
		Phase = EMatchPhase::NotStarted;
		Result = EMatchResult::InProgress;
		SideToAct = EFaction::Player;
		TurnNumber = 0;
		OpponentTurnCount = 0;
		OpponentRule = EOpponentRule::None;
		Seed = 0;
	}
}
