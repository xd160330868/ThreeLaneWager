#include "TLWContent/TLWRewardPool.h"

namespace TLW
{
	void FRewardPool::Initialize(const TArray<FName>& InPoolCardIds)
	{
		// TODO(第 4 天)
	}

	bool FRewardPool::HasAvailableRewards(int32 CurrentDeckSize) const
	{
		// TODO(第 4 天)
		return false;
	}

	void FRewardPool::RollChoices(FRandomStream& Stream, TArray<FName>& OutCardIds) const
	{
		// TODO(第 4 天)
	}

	void FRewardPool::MarkTaken(FName CardId)
	{
		// TODO(第 4 天)
	}

	bool FRewardPool::IsTaken(FName CardId) const
	{
		return false;
	}

	void FRewardPool::Reset() {}
}
