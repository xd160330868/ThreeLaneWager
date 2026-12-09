#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TLWOpponentDeckData.generated.h"

/**
 * 一个对手的牌组：DT_Opponents 的 DeckAssetName 列填资产名（例如 DA_Deck_Butcher），
 * 库里会用这份牌组覆盖表里的 DeckCardIds。卡 Id 可以重复。
 */
UCLASS(BlueprintType)
class TLWDATA_API UTLWOpponentDeckData : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TLW|Deck")
	TArray<FName> CardIds;
};
