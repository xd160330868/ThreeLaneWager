#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWUiTypes.h"
#include "TLWGame/TLWUIScreen.h"
#include "TLWPileScreenWidget.generated.h"

class UButton;
class UTextBlock;
class UScrollBox;
class UGridPanel;
class UCanvasPanel;
class UVerticalBox;
class UTLWCardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWPileScreenClosed);

/** 选牌模式按「确定」：带回选中的下标（以后要多选，所以是数组） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTLWPileSelectionConfirmed, const TArray<int32>&, SelectedIndices);

/** 牌堆里一张卡的点击代理 */
UCLASS()
class TLWGAME_API UTLWPileCardEntry : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 CardIndex = 0;
	UPROPERTY() TWeakObjectPtr<class UTLWPileScreenWidget> Owner;

	UFUNCTION()
	void HandleClicked(class UTLWCardWidget* Card);
};

/** 牌堆界面里要显示的一张牌 */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWPileCardView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	int32 Cost = 0;

	/** 法术牌不显示攻/血 */
	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	bool bIsMinion = true;

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	int32 Attack = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	int32 Health = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	int32 Shield = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pile")
	FText Description;
};

/**
 * 牌堆界面：按堆类型把卡牌铺成网格（每行 9 张，横纵间距 10），可上下滚动。
 * 具体显示哪些牌由 GameMode 通过 ShowCards 灌进来——界面不认识规则层。
 */
UCLASS(Abstract)
class TLWGAME_API UTLWPileScreenWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPileScreenClosed OnClosed;

	/** 切换显示哪一堆（只改标题） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowPile(ETLWPileKind InKind);

	/** 灌入要显示的卡牌（每张用 WBP_Card 呈现） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowCards(const TArray<FTLWPileCardView>& Cards);

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	ETLWPileKind GetCurrentPile() const { return CurrentPile; }

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	int32 GetDisplayedCount() const { return DisplayedCount; }

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWPileSelectionConfirmed OnSelectionConfirmed;

	/**
	 * 进入选牌模式：卡牌可点、选中放大变绿，「确定」出现且未选时不可点。
	 * MaxSelect 是上限（1 = 单选；>1 为以后的多选预留）。
	 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void BeginSelectMode(int32 MaxSelect, const FText& InTitle);

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void EndSelectMode();

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	bool IsSelecting() const { return bSelecting; }

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	const TArray<int32>& GetSelectedIndices() const { return SelectedIndices; }

	/** 每行张数（与 WBP 里 1440 宽 = 9 × (140+20) 对齐） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|UI")
	int32 CardsPerRow = 9;

	/** 每张牌四周的填充（横纵都 10） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|UI")
	float CardPadding = 10.0f;

	/** 卡面宽度（与 WBP_Card 的 SizeBox 一致）：用来定内容宽度 = CardsPerRow × (CardWidth + 2×CardPadding) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|UI")
	float CardWidth = 140.0f;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void HandleCloseClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> TitleLabel;

	/** 垂直滚动容器 */
	/** 容器（用来在缺控件时运行时兜底创建滚动区） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UCanvasPanel> PanelColumn;

	/** 旧版的竖向列表：若还在就隐藏，避免和网格重复 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UVerticalBox> CardList;

	/** 美术在 WBP_PileScreen 里建好的滚动框：牌一律塞进它，代码不再自建滚动区 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UScrollBox> CardBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UScrollBox> CardScroll;

	/** 网格容器（每行 CardsPerRow 张）；GridPanel 的列数由代码显式设置 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UGridPanel> CardGrid;

	/** 运行时兜底：把滚动内容的宽度定成 9 列的宽度，否则 GridPanel 会被压成一列 */
	UPROPERTY()
	TObjectPtr<class USizeBox> GridSizer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> CloseButton;

	/** 选牌模式的确定键：仅查看牌堆时隐藏 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UButton> ConfirmButton;

	UFUNCTION()
	void HandleConfirmClicked();

	/** 卡牌控件类；留空时自动加载 WBP_Card */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TLW|UI")
	TSubclassOf<UTLWCardWidget> CardWidgetClass;

private:
	ETLWPileKind CurrentPile = ETLWPileKind::DrawPile;
	int32 DisplayedCount = 0;

	// —— 选牌模式 ——
	bool bSelecting = false;
	int32 MaxSelect = 1;
	FText SelectTitle;
	TArray<int32> SelectedIndices;
	TArray<TObjectPtr<class UTLWPileCardEntry>> CardEntries;

	void HandleCardClicked(int32 CardIndex);
	void RefreshSelectionVisuals();
	void RefreshConfirmState();

public:
	/** 卡牌点击代理：把「点了第几张」带回来 */
	void NotifyCardClicked(int32 CardIndex) { HandleCardClicked(CardIndex); }
	void ClearGrid();
	TSubclassOf<UTLWCardWidget> ResolveCardClass();

	/** 保证 CardScroll / CardGrid 存在：WBP 里没有就在运行时建一个（1440×880，标题下方） */
	void EnsureGrid();
};
