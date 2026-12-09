#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TLWCardTableTypes.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCardTableRow.generated.h"

/**
 * 卡牌数据表行（DT_Cards）。
 * - 随从卡：战斗属性（Minion）+ 可选的效果（Effects，出场自动结算或回合被动）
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

	/** 是否属于初始牌（初始牌不会进战后奖励池） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	bool bStarter = false;

	/** 是否真的发到玩家的初始牌组里（试金石这类调试牌 = false） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	bool bInStarterDeck = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	int32 Cost = 0;

	/** 仅随从卡有意义 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minion")
	FTLWMinionStats Minion;

	/** 两类卡都可能有（法术=出牌效果；随从=出场效果或回合被动） */
	/**
	 * 这张卡的全部效果（可多条）：每条自带 种类 / 数值 / 目标范围 / 触发时机。
	 * 冲锋用「GrantCharge + SelfLane + 立即」表示，不再需要单独的 Keywords 列。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TArray<FTLWCardEffect> Effects;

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
