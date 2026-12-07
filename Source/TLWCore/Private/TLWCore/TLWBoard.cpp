#include "TLWCore/TLWBoard.h"

namespace TLW
{
	FBoard::FBoard()
	{
		Slots.SetNum(Rules::LaneCount * 2);
	}

	int32 FBoard::ToIndex(EFaction Side, ELane Lane) const
	{
		const int32 SideIndex = (Side == EFaction::Player) ? 0 : 1;
		return SideIndex * Rules::LaneCount + static_cast<int32>(Lane);
	}

	bool FBoard::IsOccupied(EFaction Side, ELane Lane) const
	{
		return Slots[ToIndex(Side, Lane)].IsSet();
	}

	FCardInstance* FBoard::GetCard(EFaction Side, ELane Lane)
	{
		TOptional<FCardInstance>& Slot = Slots[ToIndex(Side, Lane)];
		return Slot.IsSet() ? &Slot.GetValue() : nullptr;
	}

	const FCardInstance* FBoard::GetCard(EFaction Side, ELane Lane) const
	{
		const TOptional<FCardInstance>& Slot = Slots[ToIndex(Side, Lane)];
		return Slot.IsSet() ? &Slot.GetValue() : nullptr;
	}

	bool FBoard::Place(EFaction Side, ELane Lane, const FCardInstance& Card)
	{
		TOptional<FCardInstance>& Slot = Slots[ToIndex(Side, Lane)];
		if (Slot.IsSet())
		{
			return false;
		}

		FCardInstance Placed = Card;
		Placed.Owner = Side;
		Placed.Lane = Lane;
		Slot = Placed;
		return true;
	}

	void FBoard::Remove(EFaction Side, ELane Lane)
	{
		Slots[ToIndex(Side, Lane)].Reset();
	}

	bool FBoard::HasAnyCard(EFaction Side) const
	{
		for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
		{
			const FCardInstance* Card = GetCard(Side, static_cast<ELane>(LaneIndex));
			if (Card != nullptr && Card->IsAlive())
			{
				return true;
			}
		}
		return false;
	}

	void FBoard::CollectInAttackOrder(EFaction Side, TArray<FCardInstance*>& OutCards)
	{
		OutCards.Reset();
		// ELane 的枚举顺序就是攻击顺序：左 → 中 → 右（第 4 节第 4 步）
		for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
		{
			FCardInstance* Card = GetCard(Side, static_cast<ELane>(LaneIndex));
			if (Card != nullptr && Card->IsAlive())
			{
				OutCards.Add(Card);
			}
		}
	}

	void FBoard::Reset()
	{
		for (TOptional<FCardInstance>& Slot : Slots)
		{
			Slot.Reset();
		}
	}
}
