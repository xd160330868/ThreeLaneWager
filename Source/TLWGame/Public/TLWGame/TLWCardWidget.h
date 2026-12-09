#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCardWidget.generated.h"

class UTextBlock;
class UBorder;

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
	/** 填充一张卡：名称 / 费用 / 攻 / 血 / 护盾（护盾显示为 +N，0 时不显示）/ 描述 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetCardData(const FText& InName, int32 InCost, int32 InAttack, int32 InHealth, int32 InShield, const FText& InDescription, bool bInIsMinion = true);

	/** 只更新攻/血/盾三个数值（受击后立刻刷新，不动名字与描述） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetStats(int32 InAttack, int32 InHealth, int32 InShield);

	/** 空卡位状态（场上没牌时） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetEmpty();

	/** 当前显示的名称（调试/测试用） */
	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	FText GetDisplayName() const { return DisplayName; }

	/** 从规则层的卡定义填充；数值由调用方给（场上取的是 AttributeSet 的当前值） */
	void SetFromDefinition(const TLW::FCardDefinition& Definition, int32 InAttack, int32 InHealth, int32 InShield);

	/** 费用与描述（卡面下方/左上角那块） */
	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	int32 GetDisplayCost() const { return DisplayCost; }

	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	int32 GetDisplayAttack() const { return DisplayAttack; }

	/** 被点（手牌用它出牌） */
	UPROPERTY(BlueprintAssignable, Category = "TLW|Card")
	FOnTLWCardClicked OnCardClicked;

	/** 绑一个「这张卡代表谁」的标记：手牌下标等，回调时原样带回 */
	UPROPERTY(BlueprintReadWrite, Category = "TLW|Card")
	int32 CardSlotIndex = INDEX_NONE;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 攻击前冲：朝指定方向位移一小段再回位（场上卡用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void PlayLungeTowards(const FVector2D& Direction, float Distance = 26.0f, float Duration = 0.28f);

	/** 受击闪红：整张卡略变红后恢复 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void PlayHitFlash(float Duration = 0.32f);

	/** 入场：从 FromOffset（槽位坐标系的偏移）滑入到槽位；对手召唤用它从上方滑下 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void PlaySummonSlideIn(const FVector2D& FromOffset, float Duration = 0.35f);

	/** 只有手牌里的卡可以拖（场上卡位不可拖） */
	UPROPERTY(BlueprintReadWrite, Category = "TLW|Card")
	bool bDraggable = false;

	/** 可点：置为 true 时卡面参与命中测试并抛 OnCardClicked（奖励界面靠它选牌） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetClickable(bool bInClickable);

	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	bool IsClickable() const { return bClickable; }

	/** 剩余攻击次数：填 N 个「●」，0 则清空（用于「本回合还能攻击几次」） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetAttackCount(int32 Remaining, int32 MaxCount = 1);

	/** 选中态：略微放大 + 变绿（牌堆的选牌模式用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Card")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "TLW|Card")
	bool IsSelected() const { return bSelected; }

	/** 所属手牌区（拖拽时用来上报面板坐标） */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|Card")
	TObjectPtr<class UTLWHandWidget> OwningHand;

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

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardCost;

	/** 名字沿用美术在 WBP 里起的（注意拼写是 Discription） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> CardDiscription;

	/** 卡面底框：受击闪红改它的颜色 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UBorder> CardFrame;

	/** 剩余攻击次数（● × N），WBP_Card 里叫 AttackCount */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Card")
	TObjectPtr<UTextBlock> AttackCount;

private:
	void ApplyText(UTextBlock* Target, const FText& Text) const;

	class UTLWHandWidget* FindHandWidget() const;
	FVector2D ToHandPanelPosition(const FPointerEvent& InMouseEvent) const;

	bool bMouseCaptured = false;
	bool bClickable = false;
	bool bSelected = false;
	FLinearColor SelectedBaseColor = FLinearColor::White;
	bool bSelectionTintApplied = false;
	FVector2D PressScreenPosition = FVector2D::ZeroVector;

	// —— 演出状态（<0 表示不在播）——
	float LungeTimeLeft = -1.0f;
	float LungeDuration = 0.28f;
	FVector2D LungeOffset = FVector2D::ZeroVector;
	float FlashTimeLeft = -1.0f;
	float FlashDuration = 0.32f;
	FLinearColor CardFrameBaseColor = FLinearColor::White;

	// 入场滑入
	float SlideTimeLeft = -1.0f;
	float SlideDuration = 0.35f;
	FVector2D SlideFrom = FVector2D::ZeroVector;

	FText DisplayName;
	int32 DisplayCost = 0;
	int32 DisplayAttack = 0;
	bool bIsMinionCard = true;
};
