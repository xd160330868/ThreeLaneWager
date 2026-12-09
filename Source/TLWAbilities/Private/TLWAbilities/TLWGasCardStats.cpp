#include "TLWAbilities/TLWGasCardStats.h"

#include "Engine/World.h"
#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWGasMatchValues.h"
#include "TLWAbilities/TLWMatchActor.h"
#include "TLWAbilities/TLWSideActor.h"
#include "TLWAbilities/TLWCardActor.h"
#include "TLWAbilities/TLWCardAttributeSet.h"
#include "TLWAbilities/TLWEffectAssetLibrary.h"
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
		UTLWEffectAssetLibrary::ApplyDamage(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));

		// 资产若因缺失/配置问题没生效，退回瞬态 GE —— 数值必须真的动起来
		if (FMath::RoundToInt(Attributes->GetShield()) == BeforeShield && FMath::RoundToInt(Attributes->GetHealth()) == BeforeHealth)
		{
			UTLWEffectLibrary::ApplyDamage(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
		}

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
			const int32 BeforeAttack = GetAttack();
			UTLWEffectAssetLibrary::ApplyAttackBuff(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
			if (GetAttack() == BeforeAttack)
			{
				UTLWEffectLibrary::ApplyAttackBuff(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
			}

			// 削弱（负值）不能把攻击压到 0 以下：与 FPlainCardStats 的行为保持一致
			if (GetAttack() < 0)
			{
				Actor->GetCardAttributes()->SetAttack(0.0f);
			}
		}
	}

	void FGasCardStats::AddShield(int32 Amount)
	{
		if (IsValidStats() && Amount != 0)
		{
			const int32 BeforeShieldValue = GetShield();
			UTLWEffectAssetLibrary::ApplyShield(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
			if (GetShield() == BeforeShieldValue)
			{
				UTLWEffectLibrary::ApplyShield(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));
			}
		}
	}

	void FGasCardStats::AddHealth(int32 Amount)
	{
		if (!IsValidStats() || Amount == 0)
		{
			return;
		}

		const int32 BeforeHealth = GetHealth();
		UTLWEffectAssetLibrary::ApplyHealthBuff(Actor->GetTLWAbilitySystemComponent(), Actor->GetTLWAbilitySystemComponent(), static_cast<float>(Amount));

		// 资产缺失时退回：直接改属性（当前生命与上限一起长）
		if (GetHealth() == BeforeHealth)
		{
			UTLWCardAttributeSet* Attributes = Actor->GetCardAttributes();
			const float NewMax = Attributes->GetMaxHealth() + static_cast<float>(Amount);
			Attributes->SetMaxHealth(NewMax);
			Attributes->SetHealth(Attributes->GetHealth() + static_cast<float>(Amount));
		}
	}

	void FGasCardStats::Heal(int32 Amount)
	{
		if (!IsValidStats() || Amount <= 0)
		{
			return;
		}

		// 治疗钳制在上限：不允许超过 MaxHealth
		UTLWCardAttributeSet* Attributes = Actor->GetCardAttributes();
		const float Max = Attributes->GetMaxHealth();
		const float Healed = FMath::Min(Max, Attributes->GetHealth() + static_cast<float>(Amount));
		Attributes->SetHealth(Healed);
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

	TSharedPtr<IResourcePool> FGasStatsFactory::CreateResourcePool(EFaction Side, int32 MaxEnergy, int32 InitialEnergy)
	{
		UWorld* WorldPtr = World.Get();
		if (WorldPtr == nullptr)
		{
			return nullptr;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATLWSideActor* SideActor = WorldPtr->SpawnActor<ATLWSideActor>(ATLWSideActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (SideActor == nullptr)
		{
			return nullptr;
		}

		SideActor->InitializeEnergy(MaxEnergy, InitialEnergy);
		return MakeShared<FGasResourcePool>(SideActor);
	}

	TSharedPtr<IScaleState> FGasStatsFactory::CreateScaleState(int32 InitialValue)
	{
		UWorld* WorldPtr = World.Get();
		if (WorldPtr == nullptr)
		{
			return nullptr;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATLWMatchActor* MatchActor = WorldPtr->SpawnActor<ATLWMatchActor>(ATLWMatchActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (MatchActor == nullptr)
		{
			return nullptr;
		}

		MatchActor->InitializeScale(InitialValue);
		return MakeShared<FGasScaleState>(MatchActor);
	}
}