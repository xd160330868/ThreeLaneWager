#pragma once

#include "CoreMinimal.h"
#include "TLWGame/TLWUIScreen.h"
#include "TLWEndWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWEndAction);

/**
 * 结算界面（WBP_End）：
 *   WinOrLose —— 「你赢了」/「你输了」
 *   PlayAgain —— 开新的一局
 *   ToMainMenu —— 回主菜单
 *   TryAgain  —— 读档重打本场（只在输掉时出现）
 */
UCLASS()
class TLWGAME_API UTLWEndWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWEndAction OnPlayAgainRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWEndAction OnToMainMenuRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWEndAction OnTryAgainRequested;

	/** 按胜负设置文字与「重打」按钮的可见性 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowResult(bool bPlayerWon);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> WinOrLose;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> PlayAgain;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> ToMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> TryAgain;

	UFUNCTION() void HandlePlayAgainClicked();
	UFUNCTION() void HandleToMainMenuClicked();
	UFUNCTION() void HandleTryAgainClicked();
};
