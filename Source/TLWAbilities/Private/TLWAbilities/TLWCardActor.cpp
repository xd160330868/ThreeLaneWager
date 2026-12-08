#include "TLWAbilities/TLWCardActor.h"

#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWCardAttributeSet.h"

ATLWCardActor::ATLWCardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystem = CreateDefaultSubobject<UTLWAbilitySystemComponent>(TEXT("AbilitySystem"));
	CardAttributes = CreateDefaultSubobject<UTLWCardAttributeSet>(TEXT("CardAttributes"));
}

UAbilitySystemComponent* ATLWCardActor::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

UTLWAbilitySystemComponent* ATLWCardActor::GetTLWAbilitySystemComponent() const
{
	return AbilitySystem;
}

UTLWCardAttributeSet* ATLWCardActor::GetCardAttributes() const
{
	return CardAttributes;
}

void ATLWCardActor::InitializeFromDefinition(const TLW::FCardDefinition& Definition)
{
	CardId = Definition.Id;
	if (AbilitySystem == nullptr || CardAttributes == nullptr)
	{
		return;
	}

	AbilitySystem->InitForActor(this);

	// 先上限再当前值：Health 的钳位依赖 MaxHealth
	AbilitySystem->SetBaseAttributeValue(CardAttributes->GetMaxHealthAttribute(), static_cast<float>(Definition.Health));
	AbilitySystem->SetBaseAttributeValue(CardAttributes->GetHealthAttribute(), static_cast<float>(Definition.Health));
	AbilitySystem->SetBaseAttributeValue(CardAttributes->GetAttackAttribute(), static_cast<float>(Definition.Attack));
	AbilitySystem->SetBaseAttributeValue(CardAttributes->GetShieldAttribute(), static_cast<float>(Definition.Shield));
}
