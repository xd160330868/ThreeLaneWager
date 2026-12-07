#pragma once

#include "CoreMinimal.h"

namespace TLW
{
	class FCombatState;

	/**
	 * 「刻度到 ±10 立即结束本场」的唯一实现（第 4 节：胜负、第 11 节第 3 条）。
	 * 判定本身只认 FScale::GetWinner；攻击结算与回合引擎都走这里，避免两处各写一遍。
	 */
	class TLWRULES_API FMatchOutcome
	{
	public:
		/** 已分胜负返回 true；本次判定出新结果也返回 true */
		static bool ApplyIfDecided(FCombatState& State);
	};
}
