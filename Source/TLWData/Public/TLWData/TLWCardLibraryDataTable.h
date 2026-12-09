#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardLibrary.h"

class UDataTable;

namespace TLW
{
	/**
	 * 把 DataTable 资产接成规则层的 FCardLibrary（第 13 节：数据驱动、新增内容不改代码）。
	 * Initialize 时一次性把行转成结构体并缓存：之后只读，返回的指针在库存活期内稳定。
	 */
	class TLWDATA_API FCardLibraryDataTable : public FCardLibrary
	{
	public:
		virtual ~FCardLibraryDataTable() override;

		/**
		 * 两个表都可以为空：空表就是「查不到」，不崩。
		 * 奖励池不再单独建表：卡表里勾了 bInReward 的卡就是可被奖励获得的卡。
	 * 初始牌组也不从卡表推导（由 GameMode 的显式列表 / 数据资产提供）。
		 * InOpponentOrder 为空时，按人格行的 MatchOrder 升序生成三场顺序。
		 */
		void Initialize(const UDataTable* InCardTable, const UDataTable* InOpponentTable, const TArray<FName>& InOpponentOrder);

		virtual const FCardDefinition* FindCard(FName CardId) const override;
		virtual bool FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const override;
		virtual void GetRewardPool(TArray<FName>& OutCardIds) const override;
		/** 数据表不再决定开局牌组（由 DA_StarterDeck / 蓝图覆盖提供），这里返回空 */
		virtual void GetStarterDeck(TArray<FName>& OutCardIds) const override;
		virtual void GetOpponentOrder(TArray<FName>& OutProfileIds) const override;

		int32 NumCards() const;
		int32 NumOpponents() const;

	private:
		TArray<FCardDefinition> Cards;
		TMap<FName, int32> CardIndexById;

		TArray<FOpponentProfile> Opponents;
		TMap<FName, int32> OpponentIndexById;

		TArray<FName> RewardPoolCardIds;
		TArray<FName> OpponentOrder;
		TMap<FName, int32> MatchOrderById;
	};
}
