#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TLWEffectLibrary.generated.h"

class UAbilitySystemComponent;

/**
 * 卡牌效果 → GameplayEffect 的最小入口。
 * 现在用运行时构造的瞬态 GE（可测、零资产依赖），等效果稳定后再落成 GE 资产。
 */
UCLASS()
class TLWABILITIES_API UTLWEffectLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 造成伤害：走 IncomingDamage 元属性，由属性集按「先盾后血」结算 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyDamage(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount);

	/** 永久攻击 +Amount（磨刀 / 军旗） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyAttackBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount);

	/** 护盾 +Amount（可叠加，第 5.1 节） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyShield(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Amount);
};
