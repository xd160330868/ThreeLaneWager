#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWSpeedButtonWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWSpeedClicked);

/**
 * 演出倍速按钮（WBP_SpeedButton 的父类）。
 * WBP 里可以有 Button/ButtonLabel；没有就在 RebuildWidget 里自己搭一个，保证一定点得到。
 */
UCLASS()
class TLWGAME_API UTLWSpeedButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWSpeedClicked OnSpeedClicked;

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetSpeedText(const FText& InText);

	/** 确保内部按钮已绑到 OnSpeedClicked（幂等；WBP 实例不一定会走 RebuildWidget，所以外部也调一次） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void EnsureWired();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION()
	void HandleClicked();

	/** WBP 里可选：不建也行，RebuildWidget 会兜底创建 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<class UButton> ActionButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<class UTextBlock> ButtonLabel;

private:
	void EnsureLayout();
	bool bLayoutBuilt = false;
};
