#include "TLWGame/TLWPauseMenuWidget.h"

#include "Components/Button.h"

void UTLWPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ResumeButton != nullptr) { ResumeButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleResumeClicked); }
	if (RestartButton != nullptr) { RestartButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleRestartClicked); }
	if (SaveButton != nullptr) { SaveButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleSaveClicked); }
	if (LoadButton != nullptr) { LoadButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleLoadClicked); }
	if (MainMenuButton != nullptr) { MainMenuButton->OnClicked.AddDynamic(this, &UTLWPauseMenuWidget::HandleMainMenuClicked); }
}

void UTLWPauseMenuWidget::HandleResumeClicked() { OnResume.Broadcast(); }
void UTLWPauseMenuWidget::HandleRestartClicked() { OnRestartMatch.Broadcast(); }
void UTLWPauseMenuWidget::HandleSaveClicked() { OnSaveRequested.Broadcast(); }
void UTLWPauseMenuWidget::HandleLoadClicked() { OnLoadRequested.Broadcast(); }
void UTLWPauseMenuWidget::HandleMainMenuClicked() { OnReturnToMainMenu.Broadcast(); }
