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
