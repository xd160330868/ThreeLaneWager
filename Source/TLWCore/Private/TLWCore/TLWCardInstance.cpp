#include "TLWCore/TLWCardInstance.h"

namespace TLW
{
	int32 FCardInstance::GetAttack() const { return Stats.IsValid() ? Stats->GetAttack() : 0; }
	int32 FCardInstance::GetHealth() const { return Stats.IsValid() ? Stats->GetHealth() : 0; }
	int32 FCardInstance::GetShield() const { return Stats.IsValid() ? Stats->GetShield() : 0; }
	int32 FCardInstance::GetMaxHealth() const { return Stats.IsValid() ? Stats->GetMaxHealth() : 0; }

	bool FCardInstance::IsAlive() const { return Stats.IsValid() && Stats->GetHealth() > 0; }

bool FCardInstance::IsPlayable() const { return Stats.IsValid(); }

	int32 FCardInstance::GetPowerScore() const { return GetAttack() + GetHealth(); }

	void FCardInstance::SnapshotStats()
	{
		Stats = MakeShared<FPlainCardStats>(GetAttack(), GetHealth(), GetShield());
	}

	FDamageOutcome FCardInstance::ApplyDamage(int32 Amount)
	{
		if (!Stats.IsValid())
		{
			return FDamageOutcome();
		}
		return Stats->ApplyDamage(Amount);
	}

	void FCardInstance::AddAttack(int32 Amount)
	{
		if (Stats.IsValid())
		{
			Stats->AddAttack(Amount);
		}
	}

	void FCardInstance::AddShield(int32 Amount)
	{
		if (Stats.IsValid())
		{
			Stats->AddShield(Amount);
		}
	}

	void FCardInstance::ResetForPlay(const FCardDefinition& InDefinition, EFaction InOwner, int32 InInstanceId, IMatchValueFactory* StatsFactory)
	{
		Definition = InDefinition;
		Owner = InOwner;
		InstanceId = InInstanceId;

		// 数值来源：有工厂（GAS）就走工厂，否则用内存实现
		if (StatsFactory != nullptr)
		{
			Stats = StatsFactory->CreateStats(Definition);
		}
		if (!Stats.IsValid())
		{
			Stats = MakeShared<FPlainCardStats>(Definition.Attack, Definition.Health, Definition.Shield);
		}

		// 冲锋牌进场当回合就能攻击，其余要等下一个自己的回合（第 4 节：冲锋）
		// 冲锋 = 配置了「GrantCharge + 立即」效果；这里先按有无该效果判定，
		// 出牌流程随后会真正结算这条效果（含目标范围）
		bSummoningSick = !Definition.HasEffect(EEffectKind::GrantCharge);
		bHasAttackedThisTurn = false;
		AttacksUsedThisTurn = 0;
		AttacksPerTurn = FMath::Max(1, Definition.AttacksPerTurn);
	}

	bool FCardInstance::CanAttackNow() const
{
	return IsAlive() && !bSummoningSick && AttacksUsedThisTurn < AttacksPerTurn;
}

void FCardInstance::AddHealth(int32 Amount)
	{
		if (Stats.IsValid())
		{
			Stats->AddHealth(Amount);
		}
	}

	void FCardInstance::Heal(int32 Amount)
	{
		if (Stats.IsValid())
		{
			Stats->Heal(Amount);
		}
	}
}
