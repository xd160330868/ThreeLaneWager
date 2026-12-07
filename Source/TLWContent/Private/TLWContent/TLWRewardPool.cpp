#include "TLWContent/TLWRewardPool.h"

#include "TLWCore/TLWRulesConstants.h"

namespace TLW
{
	void FRewardPool::Initialize(const TArray<FName>& InPoolCardIds)
	{
		PoolCardIds = InPoolCardIds;
		TakenCardIds.Reset();
	}

	bool FRewardPool::HasAvailableRewards(int32 CurrentDeckSize) const
	{
		if (CurrentDeckSize >= Rules::DeckSizeLimit)
		{
			return false;
		}
		for (const FName& CardId : PoolCardIds)
		{
			if (!TakenCardIds.Contains(CardId))
			{
				return true;
			}
		}
		return false;
	}

	void FRewardPool::RollChoices(FRandomStream& Stream, TArray<FName>& OutCardIds) const
	{
		OutCardIds.Reset();

		TArray<FName> Available;
		for (const FName& CardId : PoolCardIds)
		{
			if (!TakenCardIds.Contains(CardId))
			{
				Available.Add(CardId);
			}
		}

		// 洗一遍再取前 N 张：同一随机源序列下结果确定（第 11 节第 9 条）
		for (int32 Index = Available.Num() - 1; Index > 0; --Index)
		{
			const int32 SwapIndex = Stream.RandRange(0, Index);
			if (SwapIndex != Index)
			{
				Available.Swap(Index, SwapIndex);
			}
		}

		const int32 ChoiceCount = FMath::Min(Rules::RewardChoiceCount, Available.Num());
		for (int32 Index = 0; Index < ChoiceCount; ++Index)
		{
			OutCardIds.Add(Available[Index]);
		}
	}

	void FRewardPool::MarkTaken(FName CardId) { TakenCardIds.Add(CardId); }

	bool FRewardPool::IsTaken(FName CardId) const { return TakenCardIds.Contains(CardId); }

	void FRewardPool::Reset() { TakenCardIds.Reset(); }
}
