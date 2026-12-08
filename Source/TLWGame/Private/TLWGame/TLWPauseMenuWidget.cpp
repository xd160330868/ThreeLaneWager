#include "TLWGame/TLWPauseMenuWidget.h"

#include "Components/Button.h"

void UTLWPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ResumeButton != nullptr) { ResumeButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleResumeClicked); }
	// WBP 里这颗按钮仍叫 RestartButton，但语义是「读档」
	if (RestartButton != nullptr) { RestartButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleReloadClicked); }
	if (MainMenuButton != nullptr) { MainMenuButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleMainMenuClicked); }
}

void UTLWPauseMenuWidget::HandleResumeClicked() { OnResume.Broadcast(); }
void UTLWPauseMenuWidget::HandleReloadClicked() { OnReloadRequested.Broadcast(); }
void UTLWPauseMenuWidget::HandleMainMenuClicked() { OnReturnToMainMenu.Broadcast(); }
