#include "TLWGame/TLWUiGameMode.h"

#include "TLWGame/TLWUiPlayerController.h"

ATLWUiGameMode::ATLWUiGameMode()
{
	PlayerControllerClass = ATLWUiPlayerController::StaticClass();

	// 纯 UI 游戏：不生成 Pawn，鼠标就不会被镜头抢走
	DefaultPawnClass = nullptr;
	bStartPlayersAsSpectators = false;
}

void ATLWUiGameMode::BeginPlay()
{
	Super::BeginPlay();
}
