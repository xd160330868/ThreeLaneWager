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

		void Initialize(EFaction InSide, int32 InMaxEnergy, int32 Seed);
		/** 回合开始：能量重置为上限、抽 DrawPerTurn 张 */
		void BeginTurn();
		bool CanAfford(int32 Cost) const;
		void SpendEnergy(int32 Amount);
		void Reset();
	};
}
