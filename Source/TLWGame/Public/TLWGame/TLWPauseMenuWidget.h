#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWUIScreen.h"
#include "TLWPauseMenuWidget.generated.h"

class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWPauseAction);

/** 暂停界面：继续 / 读档 / 返回主菜单（本作只有自动存档，没有手动存档按钮）。 */
UCLASS(Abstract)
class TLWGAME_API UTLWPauseMenuWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnResume;

	/** 读档：把最近一次自动存档读回来（WBP 里这个按钮叫 RestartButton） */
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnReloadRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnReturnToMainMenu;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION() void HandleResumeClicked();
	UFUNCTION() void HandleReloadClicked();
	UFUNCTION() void HandleMainMenuClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> MainMenuButton;
};
