#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Actor.h"
#include "TLWMatchActor.generated.h"

class UTLWAbilitySystemComponent;
class UTLWMatchAttributeSet;

/** 一场对局的数值宿主：ASC + UTLWMatchAttributeSet（刻度秤）。 */
UCLASS()
class TLWABILITIES_API ATLWMatchActor : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ATLWMatchActor();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UTLWAbilitySystemComponent* GetTLWAbilitySystemComponent() const;
	UTLWMatchAttributeSet* GetMatchAttributes() const;

	void InitializeScale(int32 InitialValue);

protected:
	UPROPERTY(VisibleAnywhere, Category = "TLW")
	TObjectPtr<UTLWAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UTLWMatchAttributeSet> MatchAttributes;
};
