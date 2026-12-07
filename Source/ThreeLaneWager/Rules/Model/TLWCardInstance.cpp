#include "Rules/Model/TLWCardInstance.h"

namespace TLW
{
	bool FCardInstance::IsAlive() const
	{
		// TODO(第 1 天): Health > 0
		return false;
	}

	int32 FCardInstance::GetPowerScore() const
	{
		// TODO(第 1 天): Attack + Health
		return 0;
	}

	void FCardInstance::ResetForPlay(const FCardDefinition& InDefinition, EFaction InOwner, int32 InInstanceId)
	{
		// TODO(第 1 天): 拷贝静态值、清 IsAlive 相关状态、冲锋牌 bSummoningSick = false
	}
}
