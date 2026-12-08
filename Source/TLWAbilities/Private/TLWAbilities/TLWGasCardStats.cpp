#include "TLWAbilities/TLWGasCardStats.h"

#include "Engine/World.h"
#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWCardActor.h"
#include "TLWAbilities/TLWCardAttributeSet.h"
#include "TLWAbilities/TLWEffectLibrary.h"

namespace TLW
{
	FGasCardStats::FGasCardStats(ATLWCardActor* InActor)
		: Actor(InActor)
	{
	}

	bool FGasCardStats::IsValidStats() const
	{
		return Actor.IsValid() && Actor->GetCardAttributes() != nullptr;
	}

	int32 FGasCardStats::GetAttack() const
	{
		return IsValidStats() ? FMath::RoundToInt(Actor->GetCardAttributes()->GetAttack()) : 0;
	}

	int32 FGasCardStats::GetHealth() const
	{
		return IsValidStats() ? FMath::RoundToInt(Actor->GetCardAttributes()->GetHealth()) : 0;
	}

	int32 FGasCardStats::GetMaxHealth() const
	{
		return IsValidStats() ? FMath::RoundToInt(Actor->GetCardAttributes()->GetMaxHealth()) : 0;
	}

	int32 FGasCardStats::GetShield() const
	{
		return IsValidStats() ? FMath::RoundToInt(Actor->GetCardAttributes()->GetShield()) : 0;
	}

	FDamageOutcome FGasCardStats::ApplyDamage(int32 Amount)
	{
		FDamageOutcome Outcome;
		if (!IsValidStats() || Amount <= 0)
		{
			return Outcome;
		}

		UTLWCardAttributeSet* Attributes = Actor->GetCardAttributes();
		const int32 BeforeShield = FMath::RoundToInt(Attributes->GetShield());
		const int32 BeforeHealth = FMath::RoundToInt(Attributes->GetHealth());

		// 伤害走 GE，由属性集在 PostGameplayEffectExecute 里按「先盾后血」结算
		UTLWEffectLibrary::ApplyDamage(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));

		const int32 AfterShield = FMath::RoundToInt(Attributes->GetShield());
		const int32 AfterHealth = FMath::RoundToInt(Attributes->GetHealth());

		Outcome.ShieldAbsorbed = FMath::Max(0, BeforeShield - AfterShield);
		Outcome.HealthLost = FMath::Max(0, BeforeHealth - AfterHealth);
		Outcome.Overflow = FMath::Max(0, Amount - Outcome.ShieldAbsorbed - Outcome.HealthLost);
		Outcome.bLethal = (AfterHealth <= 0);
		return Outcome;
	}

	void FGasCardStats::AddAttack(int32 Amount)
	{
		if (IsValidStats() && Amount != 0)
		{
			UTLWEffectLibrary::ApplyAttackBuff(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
		}
	}

	void FGasCardStats::AddShield(int32 Amount)
	{
		if (IsValidStats() && Amount != 0)
		{
			UTLWEffectLibrary::ApplyShield(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
		}
	}

	FGasStatsFactory::FGasStatsFactory(UWorld* InWorld)
		: World(InWorld)
	{
	}

	TSharedPtr<ICardStats> FGasStatsFactory::CreateStats(const FCardDefinition& Definition)
	{
		UWorld* WorldPtr = World.Get();
		if (WorldPtr == nullptr)
		{
			return nullptr;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATLWCardActor* Card = WorldPtr->SpawnActor<ATLWCardActor>(ATLWCardActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (Card == nullptr)
		{
			return nullptr;
		}

		Card->InitializeFromDefinition(Definition);
		++SpawnedCount;
		return MakeShared<FGasCardStats>(Card);
	}
}
