#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWSaveData.h"
#include "TLWSaveLoadInGameTypes.generated.h"

/** 游戏层存档负载：本轮状态 + 本场开局信息（局内存档只存开局） */
USTRUCT(BlueprintType)
struct TLWSAVELOADINGAME_API FTLWSavePayload
{
	GENERATED_BODY()

	/** 负载结构版本；字段语义变了就 +1 */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	int32 ContentVersion = 1;

	/** 本轮存档快照（场次、牌组、灯、战斗种子、阶段、对手） */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	bool bHasRun = false;

	/** FRunSaveData 的字节（它在 TLWContent 里是纯 C++ 结构，不进反射） */
	TArray<uint8> RunBytes;
};
