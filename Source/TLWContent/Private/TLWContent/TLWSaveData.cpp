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

		Ar << AddRewardsRemaining;
		Ar << RemoveRewardsRemaining;
		Ar << AddRewardOffers;

		int32 ConsumedCount = AddRewardConsumed.Num();
		Ar << ConsumedCount;
		if (Ar.IsLoading())
		{
			AddRewardConsumed.SetNum(ConsumedCount);
		}
		for (int32 Index = 0; Index < ConsumedCount; ++Index)
		{
			uint8 Flag = (AddRewardConsumed.IsValidIndex(Index) && AddRewardConsumed[Index]) ? 1 : 0;
			Ar << Flag;
			if (Ar.IsLoading() && AddRewardConsumed.IsValidIndex(Index))
			{
				AddRewardConsumed[Index] = Flag != 0;
			}
		}
		return true;
	}

	bool FRunSaveData::IsCompatible() const
	{
		return SaveVersion == CurrentVersion;
	}
}
