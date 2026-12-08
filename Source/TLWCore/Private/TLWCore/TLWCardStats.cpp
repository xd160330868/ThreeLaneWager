#include "TLWCore/TLWCardStats.h"

namespace TLW
{
	ICardStats::~ICardStats() = default;

	IMatchValueFactory::~IMatchValueFactory() = default;

	FPlainCardStats::FPlainCardStats(int32 InAttack, int32 InHealth, int32 InShield)
		: Attack(FMath::Max(0, InAttack))
		, Health(FMath::Max(0, InHealth))
		, MaxHealth(FMath::Max(0, InHealth))
		, ShieldValue(FMath::Max(0, InShield))
	{
	}

	int32 FPlainCardStats::GetAttack() const { return Attack; }
	int32 FPlainCardStats::GetHealth() const { return Health; }
	int32 FPlainCardStats::GetMaxHealth() const { return MaxHealth; }
	int32 FPlainCardStats::GetShield() const { return ShieldValue; }

	FDamageOutcome FPlainCardStats::ApplyDamage(int32 Amount)
	{
		FDamageOutcome Outcome;
		if (Amount <= 0)
		{
			Outcome.bLethal = (Health <= 0);
			return Outcome;
		}

		int32 Remaining = Amount;
		if (ShieldValue > 0)
		{
			Outcome.ShieldAbsorbed = FMath::Min(ShieldValue, Remaining);
			ShieldValue -= Outcome.ShieldAbsorbed;
			Remaining -= Outcome.ShieldAbsorbed;
		}

		if (Remaining > 0 && Health > 0)
		{
			Outcome.HealthLost = FMath::Min(Health, Remaining);
			Health -= Outcome.HealthLost;
			Remaining -= Outcome.HealthLost;
		}

		Outcome.Overflow = (Health > 0) ? 0 : Remaining;
		Outcome.bLethal = (Health <= 0);
		return Outcome;
	}

	void FPlainCardStats::AddAttack(int32 Amount) { Attack = FMath::Max(0, Attack + Amount); }

	void FPlainCardStats::AddShield(int32 Amount) { ShieldValue = FMath::Max(0, ShieldValue + Amount); }
}
