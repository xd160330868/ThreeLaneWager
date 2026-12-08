#include "TLWCore/TLWFactionState.h"

namespace TLW
{
	void FFactionState::Initialize(EFaction InSide, int32 InMaxEnergy, const TArray<FCardDefinition>& DeckDefinitions, int32 InSeed)
	{
		Side = InSide;
		Hand.Reset();

		if (!Pool.IsValid())
		{
			Pool = MakeShared<FPlainResourcePool>(InMaxEnergy);
		}

		Deck.OwnerSide = InSide;
		Deck.Initialize(DeckDefinitions, InSeed);
	}

	void FFactionState::SetResourcePool(TSharedPtr<IResourcePool> InPool)
	{
		if (InPool.IsValid())
		{
			Pool = InPool;
		}
	}

	void FFactionState::BeginTurn(bool bDrawCard)
	{
		if (Pool.IsValid())
		{
			Pool->ResetToMax();
		}
		if (bDrawCard)
		{
			DrawCards(Rules::DrawPerTurn);
		}
	}

	int32 FFactionState::GetEnergy() const { return Pool.IsValid() ? Pool->GetEnergy() : 0; }
	int32 FFactionState::GetMaxEnergy() const { return Pool.IsValid() ? Pool->GetMaxEnergy() : 0; }

	void FFactionState::SetEnergy(int32 Value)
	{
		if (Pool.IsValid())
		{
			Pool->SetEnergy(Value);
		}
	}

	bool FFactionState::CanAfford(int32 Cost) const { return Pool.IsValid() && Pool->CanAfford(Cost); }

	void FFactionState::SpendEnergy(int32 Amount)
	{
		if (Pool.IsValid())
		{
			Pool->Spend(Amount);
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
				Deck.Discard(Card);
				continue;
			}
			++DrawnIntoHand;
		}
		return DrawnIntoHand;
	}

	void FFactionState::Reset()
	{
		if (Pool.IsValid())
		{
			Pool->SetEnergy(0);
		}
		Hand.Reset();
		Deck.Reset();
	}
}
