#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	bool FCardInstance::IsAlive() const
	{
		return Health > 0;
	}

	int32 FCardInstance::GetPowerScore() const
	{
		// 第 6.2 节【镐头】：攻击 + 生命
		return Attack + Health;
	}

	void FCardInstance::ResetForPlay(const FCardDefinition& InDefinition, EFaction InOwner, int32 InInstanceId)
	{
		Definition = InDefinition;
		Owner = InOwner;
		InstanceId = InInstanceId;

		Attack = Definition.Attack;
		Health = Definition.Health;
		MaxHealth = Definition.Health;
		Shield = Definition.Shield;

		// 冲锋牌进场当回合就能攻击，其余要等下一个自己的回合（第 4 节：冲锋）
		bSummoningSick = !Definition.bCharge;
		bHasAttackedThisTurn = false;
	}
}
