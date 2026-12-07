#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "TLWRewardTableRow.generated.h"

/** 战后奖励池数据表行（第 5.3 节）：DT_Rewards，每行指向一张卡，一轮里最多被选一次。 */
USTRUCT(BlueprintType)
struct TLWDATA_API FTLWRewardTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	FName CardId;
};
