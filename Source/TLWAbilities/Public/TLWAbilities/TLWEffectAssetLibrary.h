#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TLWEffectAssetLibrary.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

/**
 * 效果资产的入口：这些 GE 资产（/Game/Data/Effects）用 SetByCaller 数值，
 * 因此一张资产服务所有同类卡（磨刀 +2、军旗 +1 共用 GE_Card_AttackBuff）。
 * 资产缺失时自动退回运行时构造的瞬态 GE，保证行为不变。
 */
UCLASS()
class TLWABILITIES_API UTLWEffectAssetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyAttackBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyShield(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyDamage(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude);

	/** 永久 +生命：GE 同时修改 Health 与 MaxHealth（两张属性各一个 modifier） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool ApplyHealthBuff(UAbilitySystemComponent* Source, UAbilitySystemComponent* Target, float Magnitude);

	/** 资产是否已就位（测试与启动自检用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Effect")
	static bool HasEffectAssets();
};
