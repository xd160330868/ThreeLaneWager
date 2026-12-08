#include "TLWAbilities/TLWEffectLibrary.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "TLWAbilities/TLWCardAttributeSet.h"

namespace
{
	UGameplayEffect* MakeInstantEffect(const FGameplayAttribute& Attribute, EGameplayModOp::Type Op, float Magnitude)
	{
		UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage());
		Effect->DurationPolicy = EGameplayEffectDurationType::Instant;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = Op;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Magnitude));
		Effect->Modifiers.Add(Modifier);
		return Effect;
	}

	bool ApplyToTarget(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, UGameplayEffect* Effect)
	{
		if (Target == nullptr || Effect == nullptr)
		{
			return false;
		}

		// 没有 Source 时用 Target 自己当来源（无来源的效果，如调平/初始化）
		UAbilitySystemComponent* ActualSource = (Source != nullptr) ? Source : Target;
		FGameplayEffectContextHandle Context = ActualSource->MakeEffectContext();
		Context.AddSourceObject(ActualSource->GetOwnerActor());

		// 瞬态 GE 走「直接给 UGameplayEffect*」的重载，不需要 spec 句柄
		ActualSource->ApplyGameplayEffectToTarget(Effect, Target, 1.0f, Context);
		return true;
	}
}

bool UTLWEffectLibrary::ApplyDamage(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount)
{
	if (Amount <= 0.0f)
	{
		return false;
	}
	return ApplyToTarget(Source, Target, MakeInstantEffect(UTLWCardAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, Amount));
}

bool UTLWEffectLibrary::ApplyAttackBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount)
{
	if (Amount == 0.0f)
	{
		return false;
	}
	return ApplyToTarget(Source, Target, MakeInstantEffect(UTLWCardAttributeSet::GetAttackAttribute(), EGameplayModOp::Additive, Amount));
}

bool UTLWEffectLibrary::ApplyShield(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount)
{
	if (Amount == 0.0f)
	{
		return false;
	}
	return ApplyToTarget(Source, Target, MakeInstantEffect(UTLWCardAttributeSet::GetShieldAttribute(), EGameplayModOp::Additive, Amount));
}
