#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Rules/Model/TLWCardDefinition.h"
#include "TLWCardTableRow.generated.h"

/**
 * 卡牌数据表行（第 5.1 节字段）：DT_Cards 的行类型。
 * 效果用 ID 字符串表达（"BuffAttack" / "DamageEnemyMinion" …），转换在 ToCardDefinition 里做，
 * 这样新增同类卡只加一行、不改代码（第 5.1 节、第 13 节）。
 */
USTRUCT(BlueprintType)
struct FTLWCardTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName CardId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Cost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Attack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Health = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	bool bSpell = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	bool bCharge = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Shield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName EffectId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 EffectMagnitude = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName TargetKindId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName TriggerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 TriggerMagnitude = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FText RulesText;

	/** 数据行 → 规则层静态定义 */
	TLW::FCardDefinition ToCardDefinition() const;
};
