#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TLWStarterDeckData.generated.h"

/**
 * 初始牌组数据资产：GameMode 默认读取 /Game/Data/DA_StarterDeck。
 * 想换开局牌组就改这里，或在 GameMode 蓝图子类里直接填 StarterDeckOverride。
 */
UCLASS(BlueprintType)
class TLWDATA_API UTLWStarterDeckData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** 卡 Id（DT_Cards 的行名）；可以重复，重复几次就发几张 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TLW|Deck")
	TArray<FName> CardIds;
};
