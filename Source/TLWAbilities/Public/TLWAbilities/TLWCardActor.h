#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCardActor.generated.h"

class UTLWAbilitySystemComponent;
class UTLWCardAttributeSet;

/**
 * 场上的一张卡：ASC + UTLWCardAttributeSet。
 * 从这一阶段起卡牌的攻/血/盾由 GAS 持有，规则层通过它读写。
 */
UCLASS()
class TLWABILITIES_API ATLWCardActor : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ATLWCardActor();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UTLWAbilitySystemComponent* GetTLWAbilitySystemComponent() const;
	UTLWCardAttributeSet* GetCardAttributes() const;

	/** 数据表行 → 初始攻/血/盾（进场时调用一次） */
	void InitializeFromDefinition(const TLW::FCardDefinition& Definition);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TLW")
	FName CardId;

protected:
	UPROPERTY(VisibleAnywhere, Category = "TLW")
	TObjectPtr<UTLWAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UTLWCardAttributeSet> CardAttributes;
};
