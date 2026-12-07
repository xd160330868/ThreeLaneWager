#include "Rules/Model/TLWDeck.h"

namespace TLW
{
	void FDeck::Initialize(const TArray<FCardDefinition>& Definitions, int32 Seed)
	{
		// TODO(第 1 天): 拷进 DrawPile、用 Seed 构造 Rng 并洗牌
	}

	int32 FDeck::NumDrawPile() const { return 0; }
	int32 FDeck::NumDiscardPile() const { return 0; }
	int32 FDeck::GetSeed() const { return 0; }
	const TArray<FCardDefinition>& FDeck::GetDrawPile() const { return DrawPile; }
	const TArray<FCardDefinition>& FDeck::GetDiscardPile() const { return DiscardPile; }

	bool FDeck::DrawOne(FCardInstance& OutCard)
	{
		// TODO(第 1 天)
		return false;
	}

	void FDeck::Discard(const FCardInstance& Card)
	{
		// TODO(第 1 天)
	}

	bool FDeck::AddCard(const FCardDefinition& Definition)
	{
		// TODO(第 1 天)
		return false;
	}

	void FDeck::Reset() {}

	bool FDeck::ReshuffleDiscardIntoDrawPile()
	{
		// TODO(第 1 天): 弃牌堆洗回抽牌堆
		return false;
	}
}
