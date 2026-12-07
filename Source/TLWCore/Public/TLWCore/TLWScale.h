#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	/**
	 * 双向刻度秤（第 2、3 节）：范围 −10 … +10，初始为该场开秤值。
	 * 到端值即停、不越界（第 11 节第 3 条），所以全部写入都走 Clamp。
	 */
	class TLWCORE_API FScale
	{
	public:
		explicit FScale(int32 InInitialValue = 0);

		int32 GetValue() const;
		/** 直接设值（开秤 / 重打本场），内部 Clamp */
		void SetValue(int32 InValue);

		/** 按推动者推若干格：玩家 +Amount、对手 −Amount。返回实际生效的格数（非负，已在端值处截断） */
		int32 Push(EFaction Pusher, int32 Amount);

		bool IsDecided() const;
		/** 未分胜负时返回 EMatchResult::InProgress */
		EMatchResult GetWinner() const;

		static int32 ClampValue(int32 InValue);

	private:
		int32 Value = 0;
	};
}
