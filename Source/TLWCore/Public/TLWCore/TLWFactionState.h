#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWDeck.h"
#include "TLWCore/TLWHand.h"
#include "TLWCore/TLWMatchValues.h"

namespace TLW
{
	/** 一方的运行时资源：能量（端口）、手牌、牌库（第 3 节）。 */
	class TLWCORE_API FFactionState
	{
	public:
		EFaction Side = EFaction::Player;
		FHand Hand;
		FDeck Deck;

		/** 能量来源：游戏里是 GAS 属性，测试用内存实现 */
		TSharedPtr<IResourcePool> Pool;

		/** 一次性把牌库也装好：跨场继承的牌组在下一次开局时重新洗（第 8 节） */
		void Initialize(EFaction InSide, int32 InMaxEnergy, const TArray<FCardDefinition>& DeckDefinitions, int32 InSeed);

		/** 换掉能量端口（开局时由 GAS 注入） */
		void SetResourcePool(TSharedPtr<IResourcePool> InPool);

		/** 回合开始：能量重置为上限、抽 DrawPerTurn 张（第 4 节第 1 步） */
		void BeginTurn(bool bDrawCard = true);

		int32 GetEnergy() const;
		int32 GetMaxEnergy() const;
		void SetEnergy(int32 Value);
		bool CanAfford(int32 Cost) const;
		void SpendEnergy(int32 Amount);

		/** 抽 Count 张，返回真正进手的张数；手牌上限溢出部分进弃牌堆（第 11 节第 6 条） */
		int32 DrawCards(int32 Count);

		void Reset();
	};
}
