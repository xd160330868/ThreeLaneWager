#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	void FCombatState::InitializeMatch(int32 OpeningScale, int32 InPlayerMaxEnergy, int32 InOpponentMaxEnergy, int32 InSeed)
	{
		// TODO(第 1 天): 重置棋盘、秤设为开秤值、双方资源初始化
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
	int32 FCombatState::GetOpponentTurnCount() const { return OpponentTurnCount; }
	void FCombatState::IncrementOpponentTurnCount() { ++OpponentTurnCount; }
	EOpponentRule FCombatState::GetOpponentRule() const { return OpponentRule; }
	void FCombatState::SetOpponentRule(EOpponentRule InRule) { OpponentRule = InRule; }
	int32 FCombatState::GetSeed() const { return Seed; }

	void FCombatState::Reset() {}
}
