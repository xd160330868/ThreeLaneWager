#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TLWCardTableTypes.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCardTableRow.generated.h"

/**
 * 卡牌数据表行（DT_Cards）。
 * - 随从卡：战斗属性（Minion）+ 关键字（Keywords）+ 可选的效果（Effect，出场自动结算或回合被动）
 * - 法术卡：只有 Effect（出牌时由玩家选目标，或本身无目标）
 * 两者的区别不在有没有效果，而在**目标由谁定**：随从卡不能要求玩家选目标。
 */
USTRUCT(BlueprintType)
struct TLWDATA_API FTLWCardTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FName CardId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	ETLWCardCategory Category = ETLWCardCategory::Minion;

	/** 是否属于玩家起始牌组（第 5.2 节的 12 张） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	bool bStarter = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Cost = 0;

	/** 仅随从卡有意义 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	FTLWMinionStats Minion;

	/** 仅随从卡：关键字（Card.Keyword.Charge = 冲锋），可叠加多个 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	FGameplayTagContainer Keywords;

	/** 两类卡都可能有（法术=出牌效果；随从=出场效果或回合被动） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FTLWCardEffect Effect;

	/** 附加效果：可以配多条，各自带触发时机（只允许自动目标）；主效果仍负责需要玩家选目标的那条 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TArray<FTLWCardEffect> ExtraEffects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FString RulesText;

	bool IsMinion() const { return Category == ETLWCardCategory::Minion; }
	bool IsSpell() const { return Category == ETLWCardCategory::Spell; }

	/** 数据行 → 规则层静态定义 */
	TLW::FCardDefinition ToCardDefinition() const;

	/**
	 * 结构自洽性校验（生成资产与测试都走它）：
	 * - 随从卡的效果不许要求玩家选目标（上场时没有选目标的机会）；
	 * - 法术卡必须真的有效果，否则这张牌出什么都不发生。
	 * @return 合法返回 true；否则 OutError 写明原因
	 */
	bool Validate(FString& OutError) const;
};
