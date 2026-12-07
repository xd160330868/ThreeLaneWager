#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWDeck.h"
#include "TLWCore/TLWHand.h"

namespace TLW
{
	/** 一方的运行时资源：能量、手牌、牌库（第 3 节）。 */
	class TLWCORE_API FFactionState
	{
	public:
		EFaction Side = EFaction::Player;
		int32 MaxEnergy = 0;
		int32 Energy = 0;
		FHand Hand;
		FDeck Deck;

		/** 一次性把牌库也装好：跨场继承的牌组在下一次开局时重新洗（第 8 节） */
		void Initialize(EFaction InSide, int32 InMaxEnergy, const TArray<FCardDefinition>& DeckDefinitions, int32 InSeed);
		/**
		 * 回合开始：能量重置为上限、抽 DrawPerTurn 张（第 4 节第 1 步）。
		 * bDrawCard = false 用于本场第一个玩家回合：「首回合起手 4 张」代替抽牌。
		 */
		void BeginTurn(bool bDrawCard = true);

		/** 抽 Count 张，返回真正进手的张数；手牌上限溢出部分进弃牌堆（第 11 节第 6 条） */
		int32 DrawCards(int32 Count);

		bool CanAfford(int32 Cost) const;
		void SpendEnergy(int32 Amount);
		void Reset();
	};
}
