#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWMainMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UCanvasPanel;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWMainMenuAction);

/**
 * 主界面：标题 + 开始新游戏 / 继续游戏 / 退出游戏。
 * 有 WBP 就用 WBP 里的控件；没有就在运行时自己搭一套（保证没有美术资源也能跑）。
 */
UCLASS()
class TLWGAME_API UTLWMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|Menu")
	FOnTLWMainMenuAction OnNewGameRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Menu")
	FOnTLWMainMenuAction OnContinueRequested;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Menu")
	FOnTLWMainMenuAction OnQuitRequested;

	/**
	 * 运行时兜底布局：CanvasPanel → 居中的 VerticalBox（标题 + 三颗按钮）。
	 * 必须在 AddToViewport **之前**调用——NativeConstruct 里搭已经太晚，Slate 控件树早已按空树建好。
	 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Menu")
	void EnsureDefaultLayout();

	/** 「继续游戏」是否有档可读：没有就变灰 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Menu")
	void SetContinueAvailable(bool bAvailable);

	UFUNCTION(BlueprintPure, Category = "TLW|Menu")
	bool IsContinueAvailable() const { return bContinueAvailable; }

protected:
	virtual void NativeConstruct() override;

	UFUNCTION() void HandleNewGameClicked();
	UFUNCTION() void HandleContinueClicked();
	UFUNCTION() void HandleQuitClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Menu")
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Menu")
	TObjectPtr<UButton> NewGameButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Menu")
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Menu")
	TObjectPtr<UButton> QuitButton;

	/** WBP 里没有这些控件时，运行时自己搭（标题文案） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|Menu")
	FText TitleLabel = FText::FromString(TEXT("三路赌局"));

private:
	void BindButtons();

	bool bContinueAvailable = false;
	bool bBuiltDefaultLayout = false;
};
