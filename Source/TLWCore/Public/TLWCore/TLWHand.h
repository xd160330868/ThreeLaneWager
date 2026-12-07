#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	/** 手牌，上限 HandLimit = 6（第 3 节、第 11 节第 6 条）。 */
	class TLWCORE_API FHand
	{
	public:
		int32 Num() const;
		bool IsFull() const;
		bool IsEmpty() const;

		const TArray<FCardInstance>& GetCards() const;
		const FCardInstance* GetAt(int32 Index) const;

		/** 已满时拒绝并返回 false（抽牌溢出由 TurnEngine 决定去处） */
		bool AddCard(const FCardInstance& Card);
		/** 取出并移除，OutCard 承接 */
		bool RemoveAt(int32 Index, FCardInstance& OutCard);

		void Reset();

	private:
		TArray<FCardInstance> Cards;
	};
}
