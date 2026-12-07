#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;

	/**
	 * 出牌合法性（第 11 节第 5 条）：能量不足、路已占用、手牌已满、目标非法、
	 * 阶段或归属不对，一律在这里拒绝，返回具体原因。
	 */
	class TLWRULES_API FPlayValidator
	{
	public:
		static EPlayRejection Validate(const FCombatState& State, EFaction Side, const FPlayRequest& Request);
		static bool IsLegal(const FCombatState& State, EFaction Side, const FPlayRequest& Request);
	};
}
