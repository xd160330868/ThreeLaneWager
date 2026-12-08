#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "TLWSideAttributeSet.generated.h"

#define TLW_ATTR_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/** 一方阵营的能量（第 3 节：每回合能量）。数值权威在 GAS，GE 可直接加减。 */
UCLASS()
class TLWABILITIES_API UTLWSideAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UTLWSideAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category = "Side|Attributes")
	FGameplayAttributeData Energy;
	TLW_ATTR_ACCESSORS(UTLWSideAttributeSet, Energy);

	UPROPERTY(BlueprintReadOnly, Category = "Side|Attributes")
	FGameplayAttributeData MaxEnergy;
	TLW_ATTR_ACCESSORS(UTLWSideAttributeSet, MaxEnergy);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
};
