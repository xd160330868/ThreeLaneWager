#include "TLWAbilities/TLWMatchActor.h"

#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWMatchAttributeSet.h"

ATLWMatchActor::ATLWMatchActor()
{
	PrimaryActorTick.bCanEverTick = false;
	AbilitySystem = CreateDefaultSubobject<UTLWAbilitySystemComponent>(TEXT("AbilitySystem"));
	MatchAttributes = CreateDefaultSubobject<UTLWMatchAttributeSet>(TEXT("MatchAttributes"));
}

UAbilitySystemComponent* ATLWMatchActor::GetAbilitySystemComponent() const { return AbilitySystem; }

UTLWAbilitySystemComponent* ATLWMatchActor::GetTLWAbilitySystemComponent() const { return AbilitySystem; }

UTLWMatchAttributeSet* ATLWMatchActor::GetMatchAttributes() const { return MatchAttributes; }

void ATLWMatchActor::InitializeScale(int32 InitialValue)
{
	if (AbilitySystem == nullptr || MatchAttributes == nullptr)
	{
		return;
	}

	AbilitySystem->InitForActor(this);
	AbilitySystem->SetBaseAttributeValue(MatchAttributes->GetTrustScaleAttribute(), static_cast<float>(InitialValue));
}
