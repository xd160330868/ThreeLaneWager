#include "TLWAbilities/TLWMatchAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "TLWCore/TLWRulesConstants.h"

UTLWMatchAttributeSet::UTLWMatchAttributeSet()
{
}

void UTLWMatchAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetTrustScaleAttribute())
	{
		// 到端即停、不越界（第 11 节第 3 条）
		NewValue = FMath::Clamp(NewValue, static_cast<float>(TLW::Rules::ScaleMin), static_cast<float>(TLW::Rules::ScaleMax));
	}
}

void UTLWMatchAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetTrustScaleAttribute())
	{
		SetTrustScale(FMath::Clamp(GetTrustScale(), static_cast<float>(TLW::Rules::ScaleMin), static_cast<float>(TLW::Rules::ScaleMax)));
	}
}
