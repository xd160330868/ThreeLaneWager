#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Rules/Opponent/TLWOpponentProfile.h"
#include "TLWOpponentTableRow.generated.h"

/** 人格数据表行（第 6 节）：DT_Opponents 的行类型。 */
USTRUCT(BlueprintType)
struct FTLWOpponentTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FName ProfileId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FText RulesText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	int32 OpeningScale = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	int32 EnergyPerTurn = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	FName RuleId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	TArray<FName> DeckCardIds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float Aggression = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float EmptyLanePreference = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Opponent")
	float BlockPreference = 0.5f;

	TLW::FOpponentProfile ToOpponentProfile() const;
};
