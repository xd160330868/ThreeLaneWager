#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TLWUiPlayerController.generated.h"

/**
 * 纯 UI 游戏的玩家控制器：
 * 光标常显、点击/悬停都可命中界面、输入模式是 GameAndUI（界面优先，但键盘仍可到控制器），
 * 没有 Pawn 也就没有镜头旋转。Escape 用于开合暂停界面。
 */
UCLASS()
class TLWGAME_API ATLWUiPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATLWUiPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void HandlePausePressed();
};
