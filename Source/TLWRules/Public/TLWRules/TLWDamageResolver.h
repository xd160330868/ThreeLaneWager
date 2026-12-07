#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	/** 一次伤害结算的分解（第 4 节第 4 步、第 11 节第 2 条）。 */
	struct FDamageResult
	{
		int32 ShieldAbsorbed = 0;  // 被护盾吃掉的部分
		int32 HealthLost = 0;      // 实际扣掉的生命
		int32 Overflow = 0;        // 溢出部分 → 全额推动刻度秤
		bool bLethal = false;      // 该牌是否因此离场
	};

	/** 先扣护盾、再扣生命、溢出返回（第 11 节第 2 条）。 */
	class TLWRULES_API FDamageResolver
	{
	public:
		static FDamageResult ApplyToCard(FCardInstance& Target, int32 Amount);
	};
}
