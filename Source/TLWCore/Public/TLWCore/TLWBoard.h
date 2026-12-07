#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	/**
	 * 牌桌：三路 × 双方各一个卡位（第 2 节：路）。
	 * 只负责卡位存取，不实现任何结算。
	 */
	class TLWCORE_API FBoard
	{
	public:
		FBoard();

		bool IsOccupied(EFaction Side, ELane Lane) const;
		FCardInstance* GetCard(EFaction Side, ELane Lane);
		const FCardInstance* GetCard(EFaction Side, ELane Lane) const;

		/** 路已被占用则失败（第 11 节第 5 条） */
		bool Place(EFaction Side, ELane Lane, const FCardInstance& Card);
		void Remove(EFaction Side, ELane Lane);

		bool HasAnyCard(EFaction Side) const;
		/** 按 左 → 中 → 右 返回存活卡指针（第 4 节第 4 步的攻击顺序） */
		void CollectInAttackOrder(EFaction Side, TArray<FCardInstance*>& OutCards);

		void Reset();

	private:
		int32 ToIndex(EFaction Side, ELane Lane) const;
		TArray<TOptional<FCardInstance>> Slots;
	};
}
