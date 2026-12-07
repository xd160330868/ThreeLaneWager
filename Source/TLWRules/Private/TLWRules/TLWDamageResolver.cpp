#include "TLWRules/TLWDamageResolver.h"

namespace TLW
{
	FDamageResult FDamageResolver::ApplyToCard(FCardInstance& Target, int32 Amount)
	{
		FDamageResult Result;
		if (Amount <= 0)
		{
			return Result;
		}

		int32 Remaining = Amount;

		// 第 11 节第 2 条：先扣护盾
		if (Target.Shield > 0)
		{
			Result.ShieldAbsorbed = FMath::Min(Target.Shield, Remaining);
			Target.Shield -= Result.ShieldAbsorbed;
			Remaining -= Result.ShieldAbsorbed;
		}

		// 再扣生命
		if (Remaining > 0 && Target.Health > 0)
		{
			Result.HealthLost = FMath::Min(Target.Health, Remaining);
			Target.Health -= Result.HealthLost;
			Remaining -= Result.HealthLost;
		}

		// 生命归零后仍有余量才算溢出：溢出全额推动刻度秤
		Result.Overflow = (Target.Health > 0) ? 0 : Remaining;
		Result.bLethal = Target.Health <= 0;
		return Result;
	}
}
