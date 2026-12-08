#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWActionButtonWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWActionClicked);

/** 带文字的通用按钮控件（结束回合 / 暂停 / 牌堆按钮的共同父类）。 */
UCLASS(Abstract)
class TLWGAME_API UTLWActionButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 按钮被点（蓝图可绑，也可由 C++/GameMode 绑） */
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWActionClicked OnActionClicked;

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetLabel(const FText& InLabel);

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetInteractable(bool bInteractable);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void HandleClicked();

	/** 与控件名一一对应；缺了不崩，只是没有视觉 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> ActionButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> ButtonLabel;
};
