#include "TLWAbilities/TLWSideActor.h"

#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWSideAttributeSet.h"

ATLWSideActor::ATLWSideActor()
{
	PrimaryActorTick.bCanEverTick = false;
	AbilitySystem = CreateDefaultSubobject<UTLWAbilitySystemComponent>(TEXT("AbilitySystem"));
	SideAttributes = CreateDefaultSubobject<UTLWSideAttributeSet>(TEXT("SideAttributes"));
}

UAbilitySystemComponent* ATLWSideActor::GetAbilitySystemComponent() const { return AbilitySystem; }

UTLWAbilitySystemComponent* ATLWSideActor::GetTLWAbilitySystemComponent() const { return AbilitySystem; }

UTLWSideAttributeSet* ATLWSideActor::GetSideAttributes() const { return SideAttributes; }

void ATLWSideActor::InitializeEnergy(int32 MaxEnergy, int32 Energy)
{
	if (AbilitySystem == nullptr || SideAttributes == nullptr)
	{
		return;
	}

	AbilitySystem->InitForActor(this);
	// 先上限再当前值，否则钳位会把能量压到 0
	AbilitySystem->SetBaseAttributeValue(SideAttributes->GetMaxEnergyAttribute(), static_cast<float>(MaxEnergy));
	AbilitySystem->SetBaseAttributeValue(SideAttributes->GetEnergyAttribute(), static_cast<float>(Energy));
}
