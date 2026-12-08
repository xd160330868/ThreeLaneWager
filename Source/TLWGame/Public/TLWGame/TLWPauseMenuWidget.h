#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWPauseMenuWidget.generated.h"

class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWPauseAction);

/** 暂停界面：继续 / 重新开始本场 / 存档 / 读档 / 返回主菜单（后三项先留接口）。 */
UCLASS(Abstract)
class TLWGAME_API UTLWPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnResume;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnRestartMatch;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnSaveRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnLoadRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPauseAction OnReturnToMainMenu;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION() void HandleResumeClicked();
	UFUNCTION() void HandleRestartClicked();
	UFUNCTION() void HandleSaveClicked();
	UFUNCTION() void HandleLoadClicked();
	UFUNCTION() void HandleMainMenuClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> SaveButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> LoadButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> MainMenuButton;
};
