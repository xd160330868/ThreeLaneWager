#include "TLWAbilities/TLWEffectAssetLibrary.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "TLWAbilities/TLWEffectLibrary.h"
#include "TLWCore/TLWGameplayTags.h"

namespace
{
	const TCHAR* AttackBuffPath = TEXT("/Game/Data/Effects/GE_Card_AttackBuff.GE_Card_AttackBuff");
	const TCHAR* ShieldPath = TEXT("/Game/Data/Effects/GE_Card_Shield.GE_Card_Shield");
	const TCHAR* DamagePath = TEXT("/Game/Data/Effects/GE_Card_Damage.GE_Card_Damage");
	const TCHAR* HealthBuffPath = TEXT("/Game/Data/Effects/GE_Card_HealthBuff.GE_Card_HealthBuff");

	/** 资产存在就用资产施加；返回 false 表示没走成（调用方退回瞬态 GE） */
	bool ApplyWithAsset(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, const TCHAR* Path, float Magnitude)
	{
		if (Target == nullptr || Magnitude == 0.0f)
		{
			return false;
		}

		UGameplayEffect* Asset = LoadObject<UGameplayEffect>(nullptr, Path);
		if (Asset == nullptr)
		{
			return false;
		}

		UAbilitySystemComponent* ActualSource = (Source != nullptr) ? Source : Target;
		FGameplayEffectContextHandle Context = ActualSource->MakeEffectContext();
		Context.AddSourceObject(ActualSource->GetOwnerActor());

		// 关键：用资产**实例**造 spec。MakeOutgoingSpec(类) 取的是类 CDO，
		// 资产上配的 modifiers 会被忽略（踩过）。
		FGameplayEffectSpec Spec(Asset, Context, 1.0f);

		// 数值由卡牌数据在运行时给，资产只声明「改哪个属性」
		Spec.SetSetByCallerMagnitude(FGameplayTag(TLWTag::Data_Magnitude), Magnitude);
		ActualSource->ApplyGameplayEffectSpecToTarget(Spec, Target);
		return true;
	}
}

bool UTLWEffectAssetLibrary::ApplyAttackBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude)
{
	if (ApplyWithAsset(Source, Target, AttackBuffPath, Magnitude))
	{
		return true;
	}
	return UTLWEffectLibrary::ApplyAttackBuff(Source, Target, Magnitude);
}

bool UTLWEffectAssetLibrary::ApplyShield(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude)
{
	if (ApplyWithAsset(Source, Target, ShieldPath, Magnitude))
	{
		return true;
	}
	return UTLWEffectLibrary::ApplyShield(Source, Target, Magnitude);
}

bool UTLWEffectAssetLibrary::ApplyDamage(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude)
{
	if (ApplyWithAsset(Source, Target, DamagePath, Magnitude))
	{
		return true;
	}
	return UTLWEffectLibrary::ApplyDamage(Source, Target, Magnitude);
}

bool UTLWEffectAssetLibrary::ApplyHealthBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude)
{
	// GE_Card_HealthBuff 自己带两个 modifier（Health 与 MaxHealth 各一个），
	// 所以这里施加一次就同时提升当前生命与上限。
	if (ApplyWithAsset(Source, Target, HealthBuffPath, Magnitude))
	{
		return true;
	}
	return false;
}

bool UTLWEffectAssetLibrary::HasEffectAssets()
{
	return LoadObject<UGameplayEffect>(nullptr, AttackBuffPath) != nullptr
		&& LoadObject<UGameplayEffect>(nullptr, ShieldPath) != nullptr
		&& LoadObject<UGameplayEffect>(nullptr, DamagePath) != nullptr
		&& LoadObject<UGameplayEffect>(nullptr, HealthBuffPath) != nullptr;
}
