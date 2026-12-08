#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "TLWAbilitySystemComponent.generated.h"

/**
 * 本作的最小 ASC：卡牌 Actor 与双方阵营各挂一个。
 * 只补两个工程级入口，其余能力用 GAS 自带接口。
 */
UCLASS(ClassGroup = (TLW), meta = (BlueprintSpawnableComponent))
class TLWABILITIES_API UTLWAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	/** 给没有 PlayerState/Avatar 的非 Pawn 拥有者（卡牌 Actor、阵营管理器）初始化 */
	void InitForActor(AActor* InOwnerActor);

	/** 把某个属性的基础值直接写成 Value（进场初始化 / 调平用） */
	void SetBaseAttributeValue(const struct FGameplayAttribute& Attribute, float Value);
};
