#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Actor.h"
#include "TLWSideActor.generated.h"

class UTLWAbilitySystemComponent;
class UTLWSideAttributeSet;

/** 一方阵营的数值宿主：ASC + UTLWSideAttributeSet（能量）。 */
UCLASS()
class TLWABILITIES_API ATLWSideActor : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ATLWSideActor();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UTLWAbilitySystemComponent* GetTLWAbilitySystemComponent() const;
	UTLWSideAttributeSet* GetSideAttributes() const;

	void InitializeEnergy(int32 MaxEnergy, int32 Energy);

protected:
	UPROPERTY(VisibleAnywhere, Category = "TLW")
	TObjectPtr<UTLWAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UTLWSideAttributeSet> SideAttributes;
};
