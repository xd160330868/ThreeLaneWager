#include "TLWRules/TLWDamageResolver.h"

namespace TLW
{
	FDamageResult FDamageResolver::ApplyToCard(FCardInstance& Target, int32 Amount)
	{
		// 「先扣护盾、再扣生命、溢出推秤」的实现在数值层（游戏里是 GAS 的 AttributeSet），
		// 规则层只负责把结果翻译成自己要用的形状。
		const FDamageOutcome Outcome = Target.ApplyDamage(Amount);

		FDamageResult Result;
		Result.ShieldAbsorbed = Outcome.ShieldAbsorbed;
		Result.HealthLost = Outcome.HealthLost;
		Result.Overflow = Outcome.Overflow;
		Result.bLethal = Outcome.bLethal;
		return Result;
	}
}
