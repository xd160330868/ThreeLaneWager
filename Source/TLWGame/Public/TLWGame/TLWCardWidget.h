#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCardWidget.generated.h"

class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTLWCardClicked, UTLWCardWidget*, Card);

/**
 * 一张卡的显示控件（`WBP_Card` 的父类）。
 * 卡位与手牌都复用同一个控件，靠 `SetCardData` / `SetEmpty` 切换内容。
 */
UCLASS(Abstract)
class TLWGAME_API UTLWCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 填充一张卡：名称 + 攻 / 血 / 护盾（护盾 0 时不显示） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetCardData(const FText& InName, int32 InAttack, int32 InHealth, int32 InShield);

	/** 空卡位状态（场上没牌时） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetEmpty();

	/** 当前显示的名称（调试/测试用） */
	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	FText GetDisplayName() const { return DisplayName; }

	/** 从规则层的卡定义填充；数值由调用方给（场上取的是 AttributeSet 的当前值） */
	void SetFromDefinition(const TLW::FCardDefinition& Definition, int32 InAttack, int32 InHealth, int32 InShield);

	/** 被点（手牌用它出牌） */
	UPROPERTY(BlueprintAssignable, Category = "TLW|Card")
	FOnTLWCardClicked OnCardClicked;

	/** 绑一个「这张卡代表谁」的标记：手牌下标等，回调时原样带回 */
	UPROPERTY(BlueprintReadWrite, Category = "TLW|Card")
	int32 CardSlotIndex = INDEX_NONE;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

protected:
	/** 名字与 `WBP_Card` 里的控件名一一对应；缺了只是不显示，不崩 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardAttack;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardHealth;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardShield;

private:
	void ApplyText(UTextBlock* Target, const FText& Text) const;

	FText DisplayName;
};
