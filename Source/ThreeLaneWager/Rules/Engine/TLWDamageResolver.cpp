#include "Rules/Engine/TLWDamageResolver.h"

namespace TLW
{
	FDamageResult FDamageResolver::ApplyToCard(FCardInstance& Target, int32 Amount)
	{
		// TODO(第 1 天): 护盾 → 生命 → 溢出，护盾可叠加（第 5.1 节）
		return FDamageResult();
	}
}
