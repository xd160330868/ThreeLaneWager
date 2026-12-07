#include "TLWCore/TLWFactionState.h"

namespace TLW
{
	void FFactionState::Initialize(EFaction InSide, int32 InMaxEnergy, const TArray<FCardDefinition>& DeckDefinitions, int32 InSeed)
	{
		Side = InSide;
		MaxEnergy = InMaxEnergy;
		Energy = 0;

		Hand.Reset();

		Deck.OwnerSide = InSide;
		Deck.Initialize(DeckDefinitions, InSeed);
	}

	void FFactionState::BeginTurn(bool bDrawCard)
	{
		Energy = MaxEnergy;
		if (bDrawCard)
		{
			DrawCards(Rules::DrawPerTurn);
		}
	}

	int32 FFactionState::DrawCards(int32 Count)
	{
		int32 DrawnIntoHand = 0;
		for (int32 DrawIndex = 0; DrawIndex < Count; ++DrawIndex)
		{
			FCardInstance Card;
			if (!Deck.DrawOne(Card))
			{
				break;
			}

			if (!Hand.AddCard(Card))
			{
				// 手牌已满：抽到的牌直接进弃牌堆，不算「进了手」
				Deck.Discard(Card);
				continue;
			}
			++DrawnIntoHand;
		}
		return DrawnIntoHand;
	}

	bool FFactionState::CanAfford(int32 Cost) const
	{
		return Cost >= 0 && Energy >= Cost;
	}

	void FFactionState::SpendEnergy(int32 Amount)
	{
		Energy = FMath::Max(0, Energy - Amount);
	}

	void FFactionState::Reset()
	{
		Energy = 0;
		Hand.Reset();
		Deck.Reset();
	}
}
