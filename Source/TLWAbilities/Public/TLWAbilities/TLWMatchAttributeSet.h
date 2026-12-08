#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "TLWMatchAttributeSet.generated.h"

#define TLW_MATCH_ATTR_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 全场共享的刻度秤（第 2 节：−10 … +10，到端即停）。
 * 放进 GAS 之后，GE 可以直接推秤（例如将来「本回合额外推动 2 格」这类效果）。
 */
UCLASS()
class TLWABILITIES_API UTLWMatchAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UTLWMatchAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category = "Match|Attributes")
	FGameplayAttributeData TrustScale;
	TLW_MATCH_ATTR_ACCESSORS(UTLWMatchAttributeSet, TrustScale);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
};
