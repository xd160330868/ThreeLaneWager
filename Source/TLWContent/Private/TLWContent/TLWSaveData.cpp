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

		int32 PendingCount = PendingRewardKinds.Num();
		Ar << PendingCount;
		if (Ar.IsLoading())
		{
			PendingRewardKinds.SetNum(PendingCount);
		}
		for (int32 Index = 0; Index < PendingCount; ++Index)
		{
			uint8 Kind = PendingRewardKinds.IsValidIndex(Index) ? PendingRewardKinds[Index] : 0;
			Ar << Kind;
			if (Ar.IsLoading() && PendingRewardKinds.IsValidIndex(Index))
			{
				PendingRewardKinds[Index] = Kind;
			}
		}

		int32 UsedCount = PendingRewardUsed.Num();
		Ar << UsedCount;
		if (Ar.IsLoading())
		{
			PendingRewardUsed.SetNum(UsedCount);
		}
		for (int32 Index = 0; Index < UsedCount; ++Index)
		{
			uint8 Used = (PendingRewardUsed.IsValidIndex(Index) && PendingRewardUsed[Index]) ? 1 : 0;
			Ar << Used;
			if (Ar.IsLoading() && PendingRewardUsed.IsValidIndex(Index))
			{
				PendingRewardUsed[Index] = Used != 0;
			}
		}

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