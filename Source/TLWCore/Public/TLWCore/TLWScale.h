#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWMatchValues.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	/**
	 * 刻度秤的规则层外壳（第 2、3 节）：范围 −10 … +10，到端值即停。
	 * 真正的值存在 IScaleState 里——游戏里是 GAS 的 AttributeSet，于是 GE 也能直接推秤。
	 */
	class TLWCORE_API FScale
	{
	public:
		explicit FScale(int32 InInitialValue = 0);
		explicit FScale(TSharedPtr<IScaleState> InState);

		int32 GetValue() const;
		/** 直接设值（开秤 / 重打本场），内部按端值钳位 */
		void SetValue(int32 InValue);

		/** 按推动者推若干格：玩家 +Amount、对手 −Amount。返回实际生效格数（非负，已截断） */
		int32 Push(EFaction Pusher, int32 Amount);

		bool IsDecided() const;
		EMatchResult GetWinner() const;

		static int32 ClampValue(int32 InValue);

		/** 取底层端口（测试/表现层查真实来源用） */
		const TSharedPtr<IScaleState>& GetState() const { return State; }

	private:
		TSharedPtr<IScaleState> State;
	};
}
