#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TLWGameModeBase.generated.h"

/**
 * 战斗默认 GameMode（第 3 天接线用）。
 * 规则层不认识它：它只负责把 UMG 的输入转成 FMatch / FTurnEngine 的调用。
 */
UCLASS()
class THREELANEWAGER_API ATLWGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATLWGameModeBase();
};
