#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWUiTypes.h"
#include "TLWPileScreenWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UTLWCardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWPileScreenClosed);

/**
 * 牌堆界面：按堆类型列出卡牌（抽牌堆 / 弃牌堆 / 当前所有卡牌）。
 * 具体内容由 GameMode 通过 ShowCards 灌进来——界面不认识规则层。
 */
UCLASS(Abstract)
class TLWGAME_API UTLWPileScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPileScreenClosed OnClosed;

	/** 切换显示哪一堆（标题与数量都跟着变） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowPile(ETLWPileKind InKind);

	/** 灌入要显示的卡（每行 "名称  攻/血/盾"），TotalCount 单独显示 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowCards(const TArray<FText>& CardLines, int32 TotalCount);

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	ETLWPileKind GetCurrentPile() const { return CurrentPile; }

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	int32 GetDisplayedCount() const { return DisplayedCount; }

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void HandleCloseClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> TitleLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> CountLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UVerticalBox> CardList;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> EmptyHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> CloseButton;

	/** 列表里每行用哪种控件；留空则退回纯文本 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TLW|UI")
	TSubclassOf<UTLWCardWidget> CardWidgetClass;

private:
	ETLWPileKind CurrentPile = ETLWPileKind::DrawPile;
	int32 DisplayedCount = 0;
	void ClearList();
};
