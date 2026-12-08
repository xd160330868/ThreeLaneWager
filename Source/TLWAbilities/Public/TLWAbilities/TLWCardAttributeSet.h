#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "TLWCardAttributeSet.generated.h"

#define TLW_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 场上卡牌的战斗属性（第 5.1 节：攻 / 血 / 护盾）。
 * 从这一阶段起，卡牌的数值权威在 GAS，规则层不再自己存一份。
 */
UCLASS()
class TLWABILITIES_API UTLWCardAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UTLWCardAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData Attack;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, Attack);

	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData MaxHealth;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, MaxHealth);

	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData Health;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, Health);

	/** 关键字「护盾 N」的数值，先扣它再扣生命（第 5.1 节） */
	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData Shield;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, Shield);

	/** 护盾吸收掉的伤害量（本次结算的元数据，供表现层读） */
	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData DamageAbsorbedByShield;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, DamageAbsorbedByShield);

	/** 实际扣掉的生命（扣除护盾之后的伤害量） */
	UPROPERTY(BlueprintReadOnly, Category = "Card|Attributes")
	FGameplayAttributeData IncomingDamage;
	TLW_ATTRIBUTE_ACCESSORS(UTLWCardAttributeSet, IncomingDamage);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;

	bool IsDead() const { return GetHealth() <= 0.0f; }
};
