#include "TLWCore/TLWHand.h"

namespace TLW
{
	int32 FHand::Num() const
	{
		return Cards.Num();
	}

	bool FHand::IsFull() const
	{
		return Cards.Num() >= Rules::HandLimit;
	}

	bool FHand::IsEmpty() const
	{
		return Cards.Num() == 0;
	}

	const TArray<FCardInstance>& FHand::GetCards() const
	{
		return Cards;
	}

	const FCardInstance* FHand::GetAt(int32 Index) const
	{
		return Cards.IsValidIndex(Index) ? &Cards[Index] : nullptr;
	}

	bool FHand::AddCard(const FCardInstance& Card)
	{
		if (IsFull())
		{
			return false;
		}
		Cards.Add(Card);
		return true;
	}

	bool FHand::RemoveAt(int32 Index, FCardInstance& OutCard)
	{
		if (!Cards.IsValidIndex(Index))
		{
			return false;
		}
		OutCard = Cards[Index];
		Cards.RemoveAt(Index);
		return true;
	}

	void FHand::Reset()
	{
		Cards.Reset();
	}
}
