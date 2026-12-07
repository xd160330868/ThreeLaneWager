#pragma once

#include "CoreMinimal.h"
#include "Rules/Model/TLWCardDefinition.h"
#include "Rules/Opponent/TLWOpponentProfile.h"

namespace TLW
{
	/**
	 * 数据表访问的纯 C++ 抽象：规则层只通过它取卡牌 / 人格数据，
	 * 不直接碰 UDataTable（第 13 节：新增内容不改代码）。
	 */
	class FCardLibrary
	{
	public:
		virtual ~FCardLibrary() = default;

		virtual const FCardDefinition* FindCard(FName CardId) const = 0;
		virtual bool FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const = 0;
		/** 战后奖励池（第 5.3 节，6 张） */
		virtual void GetRewardPool(TArray<FName>& OutCardIds) const = 0;

		/** 三场的人格顺序（第 8 节：账房先生 → 屠夫 → 庄家），按场次下标取用 */
		virtual void GetOpponentOrder(TArray<FName>& OutProfileIds) const = 0;
	};

	/** 测试 / 骨架用的内存实现。 */
	class FInMemoryCardLibrary : public FCardLibrary
	{
	public:
		TMap<FName, FCardDefinition> Cards;
		TMap<FName, FOpponentProfile> OpponentProfiles;
		TArray<FName> RewardPool;
		TArray<FName> OpponentOrder;

		virtual const FCardDefinition* FindCard(FName CardId) const override;
		virtual bool FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const override;
		virtual void GetRewardPool(TArray<FName>& OutCardIds) const override;
		virtual void GetOpponentOrder(TArray<FName>& OutProfileIds) const override;
	};
}
