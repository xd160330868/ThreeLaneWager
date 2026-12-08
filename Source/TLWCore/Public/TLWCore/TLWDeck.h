#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	/**
	 * 一名玩家的抽牌堆 + 弃牌堆（第 3 节）。
	 * 抽牌堆耗尽时把弃牌堆洗回，牌组可无限循环（第 11 节第 6 条）。
	 * 洗牌只用注入的 FRandomStream，保证同种子可复现（第 11 节第 9 条）。
	 */
	class TLWCORE_API FDeck
	{
	public:
		/** 牌主，抽出来的卡自动归属该方（手牌 / 场上的 FXxx 都带 Owner） */
		EFaction OwnerSide = EFaction::Player;

		/** 数值来源工厂：游戏里由 GAS 提供，测试留空即用内存实现 */
		IMatchValueFactory* StatsFactory = nullptr;

		void Initialize(const TArray<FCardDefinition>& Definitions, int32 InSeed);

		int32 NumDrawPile() const;
		int32 NumDiscardPile() const;
		int32 GetSeed() const;

		/** 只读快照：测试要断言洗回后的顺序与数量守恒（第 11 节第 6、9 条） */
		const TArray<FCardDefinition>& GetDrawPile() const;
		const TArray<FCardDefinition>& GetDiscardPile() const;

		/** 抽一张；抽牌堆空则先洗回弃牌堆。都空则返回 false */
		bool DrawOne(FCardInstance& OutCard);
		void Discard(const FCardInstance& Card);
		/** 战后选牌 / 牌组成长（第 5.3 节，上限 DeckSizeLimit） */
		bool AddCard(const FCardDefinition& Definition);

		void Reset();

	private:
		/** 抽牌堆空时把弃牌堆洗回抽牌堆 */
		bool ReshuffleDiscardIntoDrawPile();
		static void ShuffleInPlace(TArray<FCardDefinition>& Pile, FRandomStream& Stream);

		TArray<FCardDefinition> DrawPile;
		TArray<FCardDefinition> DiscardPile;
		FRandomStream Rng;
		int32 NextInstanceId = 1;
	};
}
