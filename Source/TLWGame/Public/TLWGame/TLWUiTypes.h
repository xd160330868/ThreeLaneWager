#pragma once

#include "CoreMinimal.h"
#include "TLWUiTypes.generated.h"

/** 牌堆界面要看哪一堆 */
UENUM(BlueprintType)
enum class ETLWPileKind : uint8
{
	DrawPile     UMETA(DisplayName = "抽牌堆"),
	DiscardPile  UMETA(DisplayName = "弃牌堆"),
	AllCards     UMETA(DisplayName = "当前所有卡牌"),
};
