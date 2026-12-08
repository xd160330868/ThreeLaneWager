#include "TLWCore/TLWDeck.h"

namespace TLW
{
	void FDeck::ShuffleInPlace(TArray<FCardDefinition>& Pile, FRandomStream& Stream)
	{
		// Fisher–Yates，随机源只用注入的 FRandomStream：同种子同顺序（第 11 节第 9 条）
		for (int32 Index = Pile.Num() - 1; Index > 0; --Index)
		{
			const int32 SwapIndex = Stream.RandRange(0, Index);
			if (SwapIndex != Index)
			{
				Pile.Swap(Index, SwapIndex);
			}
		}
	}

	void FDeck::Initialize(const TArray<FCardDefinition>& Definitions, int32 InSeed)
	{
		DrawPile = Definitions;
		DiscardPile.Reset();
		NextInstanceId = 1;
		Rng.Initialize(InSeed);
		ShuffleInPlace(DrawPile, Rng);
	}

	int32 FDeck::NumDrawPile() const
	{
		return DrawPile.Num();
	}

	int32 FDeck::NumDiscardPile() const
	{
		return DiscardPile.Num();
	}

	int32 FDeck::GetSeed() const
	{
		return Rng.GetInitialSeed();
	}

	const TArray<FCardDefinition>& FDeck::GetDrawPile() const
	{
		return DrawPile;
	}

	const TArray<FCardDefinition>& FDeck::GetDiscardPile() const
	{
		return DiscardPile;
	}

	bool FDeck::DrawOne(FCardInstance& OutCard)
	{
		if (DrawPile.Num() == 0 && !ReshuffleDiscardIntoDrawPile())
		{
			return false;
		}

		const FCardDefinition Definition = DrawPile[0];
		DrawPile.RemoveAt(0);
		OutCard.ResetForPlay(Definition, OwnerSide, NextInstanceId++, StatsFactory);
		return true;
	}

	void FDeck::Discard(const FCardInstance& Card)
	{
		// 弃牌堆只记定义：一张卡回到牌组后就是「同一张牌的另一份」
		DiscardPile.Add(Card.Definition);
	}

	bool FDeck::AddCard(const FCardDefinition& Definition)
	{
		if (DrawPile.Num() + DiscardPile.Num() >= Rules::DeckSizeLimit)
		{
			return false;
		}
		DrawPile.Add(Definition);
		return true;
	}

	void FDeck::Reset()
	{
		DrawPile.Reset();
		DiscardPile.Reset();
		NextInstanceId = 1;
		Rng.Reset();
	}

	bool FDeck::ReshuffleDiscardIntoDrawPile()
	{
		if (DiscardPile.Num() == 0)
		{
			return false;
		}
		DrawPile = MoveTemp(DiscardPile);
		DiscardPile.Reset();
		ShuffleInPlace(DrawPile, Rng);
		return true;
	}
}
