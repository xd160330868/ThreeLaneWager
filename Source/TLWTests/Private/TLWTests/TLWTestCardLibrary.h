#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardLibrary.h"

namespace TLW
{
	namespace Test
	{
		/** 内存版数据源：测试固定局面时直接塞卡表 / 人格，不碰资产（第 11 节第 9 条要求可复现）。 */
		class FInMemoryCardLibrary : public FCardLibrary
		{
		public:
			TMap<FName, FCardDefinition> Cards;
			TMap<FName, FOpponentProfile> OpponentProfiles;
			TArray<FName> RewardPool;
			TArray<FName> OpponentOrder;
			TArray<FName> StarterDeck;

			virtual const FCardDefinition* FindCard(FName CardId) const override;
			virtual bool FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const override;
			virtual void GetRewardPool(TArray<FName>& OutCardIds) const override;
			virtual void GetOpponentOrder(TArray<FName>& OutProfileIds) const override;
			virtual void GetStarterDeck(TArray<FName>& OutCardIds) const override;
			};
	}
}
