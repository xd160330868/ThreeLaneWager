#include "TLWAbilities/TLWCardAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWCore/TLWGameplayTags.h"

UTLWCardAttributeSet::UTLWCardAttributeSet()
{
}

void UTLWCardAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	// 不变量：攻/盾不为负，生命不超过上限（刻度秤那一侧另有钳位，不在这里）
	if (Attribute == GetAttackAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
}

void UTLWCardAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float RawDamage = GetIncomingDamage();
		SetIncomingDamage(0.0f);

		// 第 11 节第 2 条：先扣护盾，再扣生命
		float Remaining = RawDamage;
		const float CurrentShield = GetShield();
		if (Remaining > 0.0f && CurrentShield > 0.0f)
		{
			const float Absorbed = FMath::Min(CurrentShield, Remaining);
			SetShield(CurrentShield - Absorbed);
			SetDamageAbsorbedByShield(Absorbed);
			Remaining -= Absorbed;
		}

		if (Remaining > 0.0f)
		{
			const float NewHealth = FMath::Max(0.0f, GetHealth() - Remaining);
			SetHealth(NewHealth);
		}

		if (GetHealth() <= 0.0f && GetOwningAbilitySystemComponent() != nullptr)
		{
			GetOwningAbilitySystemComponent()->AddLooseGameplayTag(TLWTag::Card_State_Dead);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
}
