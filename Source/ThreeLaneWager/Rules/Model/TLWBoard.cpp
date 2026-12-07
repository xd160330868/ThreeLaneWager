#include "Rules/Model/TLWBoard.h"

namespace TLW
{
	FBoard::FBoard()
	{
		// TODO(第 1 天): Slots 定长 LaneCount * 2
	}

	int32 FBoard::ToIndex(EFaction Side, ELane Lane) const
	{
		// TODO(第 1 天)
		return INDEX_NONE;
	}

	bool FBoard::IsOccupied(EFaction Side, ELane Lane) const
	{
		return false;
	}

	FCardInstance* FBoard::GetCard(EFaction Side, ELane Lane)
	{
		return nullptr;
	}

	const FCardInstance* FBoard::GetCard(EFaction Side, ELane Lane) const
	{
		return nullptr;
	}

	bool FBoard::Place(EFaction Side, ELane Lane, const FCardInstance& Card)
	{
		// TODO(第 1 天)
		return false;
	}

	void FBoard::Remove(EFaction Side, ELane Lane)
	{
		// TODO(第 1 天)
	}

	bool FBoard::HasAnyCard(EFaction Side) const
	{
		return false;
	}

	void FBoard::CollectInAttackOrder(EFaction Side, TArray<FCardInstance*>& OutCards)
	{
		// TODO(第 1 天): 按 ELane 枚举顺序（左→中→右）追加存活卡
	}

	void FBoard::Reset()
	{
		// TODO(第 1 天)
	}
}
