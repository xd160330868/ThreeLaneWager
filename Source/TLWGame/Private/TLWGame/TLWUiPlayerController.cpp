#include "TLWGame/TLWUiPlayerController.h"

#include "TLWGame/TLWGameModeBase.h"

ATLWUiPlayerController::ATLWUiPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ATLWUiPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
}

void ATLWUiPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent != nullptr)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATLWUiPlayerController::HandlePausePressed);
	}
}

void ATLWUiPlayerController::HandlePausePressed()
{
	if (ATLWGameModeBase* GameMode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<ATLWGameModeBase>() : nullptr)
	{
		GameMode->TogglePauseMenu();
	}
}
