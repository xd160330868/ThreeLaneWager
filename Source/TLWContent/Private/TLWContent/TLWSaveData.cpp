#include "TLWContent/TLWSaveData.h"

namespace TLW
{
	bool FRunSaveData::Serialize(FArchive& Ar)
	{
		Ar << SaveVersion;

		if (Ar.IsLoading() && !IsCompatible())
		{
			return false;
		}

		Ar << Seed;
		Ar << MatchIndex;

		uint8 PhaseValue = static_cast<uint8>(BattlePhase);
		Ar << BattleSeed;
		Ar << PhaseValue;
		Ar << OpponentId;
		if (Ar.IsLoading())
		{
			BattlePhase = static_cast<EBattlePhase>(PhaseValue);
		}
		Ar << LampsRemaining;
		Ar << TotalTurns;
		Ar << ElapsedSeconds;
		Ar << bCleared;
		Ar << PlayerDeck;
		Ar << TakenRewards;
		return true;
	}

	bool FRunSaveData::IsCompatible() const
	{
		return SaveVersion == CurrentVersion;
	}
}
