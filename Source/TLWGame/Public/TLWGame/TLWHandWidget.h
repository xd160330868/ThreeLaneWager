#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWUiFanLayout.h"
#include "TLWHandWidget.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UTLWCardWidget;

/** 一张手牌要显示的数据（由 GameMode 从会话里灌进来） */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWHandCardView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	int32 HandIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	int32 Cost = 0;

	/** 法术牌不显示攻/血（它们本来就是 0） */
	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	bool bIsMinion = true;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	int32 Attack = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	int32 Health = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	int32 Shield = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	FText Description;

	/** 需要选目标（随从或指向性法术）时为真：拖拽要显示箭头并校验落点 */
	UPROPERTY(BlueprintReadOnly, Category = "Hand")
	bool bNeedsTarget = false;
};

/** 参数都是**屏幕坐标**：Begin 给的是卡牌中心，Update/End 给的是指针位置 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTLWHandDragBegin, int32, HandIndex, FVector2D, ScreenPosition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTLWHandDragUpdate, int32, HandIndex, FVector2D, ScreenPosition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnTLWHandDragEnd, int32, HandIndex, FVector2D, ScreenPosition, bool, bCancelled);

/**
 * 手牌区：每张手牌都是一个独立控件，按扇形排布在底部中央。
 * 悬停抬升、拖拽捕获都在这里；落点是否合法、出牌与否由 GameMode 决定（通过三个委托）。
 */
UCLASS(Abstract)
class TLWGAME_API UTLWHandWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 用新的手牌数据重建（张数或身份变化时才真正重建控件） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Hand")
	void SetHandCards(const TArray<FTLWHandCardView>& InCards);

	UFUNCTION(BlueprintPure, Category = "TLW|Hand")
	int32 NumCards() const { return HandCards.Num(); }

	UFUNCTION(BlueprintPure, Category = "TLW|Hand")
	UTLWCardWidget* GetCardWidget(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "TLW|Hand")
	bool IsDragging() const { return DraggingIndex != INDEX_NONE; }

	/** 卡牌控件回调进来：悬停变化 */
	void NotifyCardHovered(UTLWCardWidget* Card, bool bHovered);

	/** 卡牌控件回调进来：拖拽三段 */
	void NotifyDragBegan(UTLWCardWidget* Card, const FVector2D& PanelPosition);
	void NotifyDragUpdated(UTLWCardWidget* Card, const FVector2D& PanelPosition);
	void NotifyDragEnded(UTLWCardWidget* Card, const FVector2D& PanelPosition, bool bCancelled);

	/** 拖拽结束后把手牌位置复原（成功出牌时由外部重建） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Hand")
	void ResetCardTransforms();

	UPROPERTY(BlueprintAssignable, Category = "TLW|Hand")
	FOnTLWHandDragBegin OnDragBegan;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Hand")
	FOnTLWHandDragUpdate OnDragUpdated;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Hand")
	FOnTLWHandDragEnd OnDragEnded;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 卡牌控件类（WBP_Card） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TLW|Hand")
	TSubclassOf<UTLWCardWidget> CardWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|Hand")
	FTLWFanLayoutParams LayoutParams;

	/** 卡牌都放在这个画布里，必须是 CanvasPanel */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|Hand")
	TObjectPtr<UCanvasPanel> CardCanvas;

private:
	void RebuildCards();
	void ApplyCardTransform(int32 Index, const FTLWFanCardTransform& Transform, float LerpAlpha);
	FVector2D PanelCenterToLocal(const FVector2D& OffsetFromBottomCenter) const;

	UPROPERTY()
	TArray<TObjectPtr<UTLWCardWidget>> CardWidgets;

	TArray<FTLWHandCardView> HandCards;
	TArray<FTLWFanCardTransform> BaseTransforms;
	TArray<FTLWFanCardTransform> CurrentTransforms;

	/** 与 CardWidgets 平行：这张牌是否需要选目标（需要则拖拽时不跟手，只出箭头） */
	TArray<bool> CardNeedsTarget;

	int32 HoveredIndex = INDEX_NONE;
	int32 DraggingIndex = INDEX_NONE;
	FVector2D DragPosition = FVector2D::ZeroVector;

	/** 面板坐标 → 屏幕坐标（面板原点在左上，卡槽位置相对底边中点） */
	FVector2D PanelToScreen(const FVector2D& PanelPosition) const;
	void UpdateHoverZOrder();
};
