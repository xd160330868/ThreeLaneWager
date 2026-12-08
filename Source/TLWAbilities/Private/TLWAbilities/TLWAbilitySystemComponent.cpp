#include "TLWAbilities/TLWAbilitySystemComponent.h"

#include "AbilitySystemGlobals.h"

void UTLWAbilitySystemComponent::InitForActor(AActor* InOwnerActor)
{
	if (InOwnerActor == nullptr)
	{
		return;
	}

	// ActorInfo 的三个角色都是同一个 Actor：卡牌与阵营都没有独立的 Pawn
	InitAbilityActorInfo(InOwnerActor, InOwnerActor);
}

void UTLWAbilitySystemComponent::SetBaseAttributeValue(const FGameplayAttribute& Attribute, float Value)
{
	if (!Attribute.IsValid())
	{
		return;
	}
	SetNumericAttributeBase(Attribute, Value);
}
