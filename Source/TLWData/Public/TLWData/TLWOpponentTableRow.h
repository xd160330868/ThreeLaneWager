#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "TLWCore/TLWOpponentProfile.h"
#include "TLWOpponentTableRow.generated.h"

/** 人格数据表行（第 6 节）：DT_Opponents 的行类型。 */
USTRUCT(BlueprintType)
struct TLWDATA_API FTLWOpponentTableRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 第几场出场（1 起）；FCardLibraryDataTable 在没显式给顺序时按它排序 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	int32 MatchOrder = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FName ProfileId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FString RulesText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	int32 OpeningScale = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	int32 EnergyPerTurn = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FName RuleId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	TArray<FName> DeckCardIds;

	/** 牌组数据资产名（例如 DA_Deck_Butcher）：填了就用资产里的牌组覆盖 DeckCardIds */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FName DeckAssetName;

	/** 战后奖励组成：AddCard / RemoveCard，写几个就给几个按钮；留空 = 默认 两张卡 + 一次删牌 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	TArray<FName> RewardKinds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float Aggression = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float EmptyLanePreference = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float BlockPreference = 0.5f;

	TLW::FOpponentProfile ToOpponentProfile() const;
};
