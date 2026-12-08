#pragma once

#include "CoreMinimal.h"
#include "TLWGame/TLWGameModeBase.h"
#include "TLWUiGameMode.generated.h"

/**
 * 纯 UI 对局：玩家不需要 Pawn、不需要镜头，
 * 交互全部发生在界面上。规则与数据仍然由 ATLWGameModeBase 负责。
 */
UCLASS()
class TLWGAME_API ATLWUiGameMode : public ATLWGameModeBase
{
	GENERATED_BODY()

public:
	ATLWUiGameMode();

protected:
	virtual void BeginPlay() override;
};
