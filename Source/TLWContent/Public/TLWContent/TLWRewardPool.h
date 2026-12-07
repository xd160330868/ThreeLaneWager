#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

namespace TLW
{
	/**
	 * 战后奖励池（第 5.3 节）：6 张，每张一轮里最多被选一次；
	 * 牌组到 DeckSizeLimit = 16 张后不再给选牌。
	 */
	class TLWCONTENT_API FRewardPool
	{
	public:
		void Initialize(const TArray<FName>& InPoolCardIds);

		bool HasAvailableRewards(int32 CurrentDeckSize) const;
		/** 随机取 RewardChoiceCount 张未选过的候选；不足则全给 */
		void RollChoices(FRandomStream& Stream, TArray<FName>& OutCardIds) const;
		void MarkTaken(FName CardId);
		bool IsTaken(FName CardId) const;

		void Reset();

	private:
		TArray<FName> PoolCardIds;
		TSet<FName> TakenCardIds;
	};
}
