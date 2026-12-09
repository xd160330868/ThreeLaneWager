#include "TLWGame/TLWPileScreenWidget.h"

#include "Components/Button.h"
#include "TLWGame/TLWCardWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/GridPanel.h"
#include "Components/SizeBox.h"
#include "Components/GridSlot.h"
#include "TLWGame/TLWCardWidget.h"

namespace
{
	FText PileTitle(ETLWPileKind Kind)
	{
		switch (Kind)
		{
		case ETLWPileKind::DiscardPile:
			return FText::FromString(TEXT("弃牌堆"));
		case ETLWPileKind::AllCards:
			return FText::FromString(TEXT("当前所有卡牌"));
		default:
			return FText::FromString(TEXT("抽牌堆"));
		}
	}
}

void UTLWPileScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CloseButton != nullptr)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UTLWPileScreenWidget::HandleCloseClicked);
		CloseButton->OnClicked.AddDynamic(this, &UTLWPileScreenWidget::HandleCloseClicked);
	}

	// 旧版竖向列表若还在就隐藏，避免与网格重复
	if (CardList != nullptr)
	{
		CardList->SetVisibility(ESlateVisibility::Collapsed);
	}

	EnsureGrid();

	ShowPile(CurrentPile);
}

void UTLWPileScreenWidget::HandleCloseClicked()
{
	OnClosed.Broadcast();
}

void UTLWPileScreenWidget::ShowPile(ETLWPileKind InKind)
{
	CurrentPile = InKind;
	if (TitleLabel != nullptr)
	{
		TitleLabel->SetText(PileTitle(InKind));
	}
}

void UTLWPileScreenWidget::EnsureGrid()
{
	if (PanelColumn == nullptr)
	{
		return;
	}

	// 滚动区：WBP 里有并且真的挂在容器上才复用；否则运行时建一个（1440×880，标题下方）
	const bool bScrollUsable = CardScroll != nullptr && CardScroll->GetParent() == PanelColumn;
	if (!bScrollUsable)
	{
		// 兜底滚动区挂到根画布并压到最底层：不能盖住标题 / 关闭 / 确定按钮
		UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
		if (HostCanvas == nullptr)
		{
			return;
		}

		CardScroll = NewObject<UScrollBox>(HostCanvas);
		HostCanvas->AddChild(CardScroll);
		if (UCanvasPanelSlot* ScrollSlot = Cast<UCanvasPanelSlot>(CardScroll->Slot))
		{
			// 中间区域：上留 90（标题），下留 110（按钮条）
			ScrollSlot->SetAnchors(FAnchors(0.05f, 0.0f, 0.95f, 1.0f));
			ScrollSlot->SetAlignment(FVector2D(0.0f, 0.0f));
			ScrollSlot->SetOffsets(FMargin(0.0f, 90.0f, 0.0f, -110.0f));
			ScrollSlot->SetZOrder(0);
		}
	}

	CardScroll->SetOrientation(EOrientation::Orient_Vertical);
	// 选牌模式下点缝隙不该被滚动条抢走鼠标：拖拽滚动作废，只留滚轮/滚动条
	CardScroll->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);

	// 若 CardGrid 已经是 ScrollBox 的直接子项（设计师手动搭的），就不用再包 SizeBox
	if (CardGrid != nullptr && CardGrid->GetParent() == CardScroll)
	{
		const int32 Columns = FMath::Max(1, CardsPerRow);
		for (int32 ColumnIndex = 0; ColumnIndex < Columns; ++ColumnIndex)
		{
			CardGrid->SetColumnFill(ColumnIndex, 1.0f);
		}
		return;
	}

	// 滚动区会把内容压成「所需宽度」，所以用一个 SizeBox 把宽度定死：9 × (140 + 2×10) = 1440
	if (GridSizer == nullptr || GridSizer->GetParent() != CardScroll)
	{
		GridSizer = NewObject<USizeBox>(CardScroll);
		CardScroll->AddChild(GridSizer);
		const float ContentWidth = FMath::Max(1, CardsPerRow) * (CardWidth + 2.0f * CardPadding);
		GridSizer->SetWidthOverride(ContentWidth);
	}

	// 网格：必须真的在 SizeBox 里
	const bool bGridUsable = CardGrid != nullptr && CardGrid->GetParent() == GridSizer;
	if (!bGridUsable)
	{
		CardGrid = NewObject<UGridPanel>(GridSizer);
		GridSizer->AddChild(CardGrid);
		if (CardGrid != nullptr)
		{
			const int32 Columns = FMath::Max(1, CardsPerRow);
			for (int32 ColumnIndex = 0; ColumnIndex < Columns; ++ColumnIndex)
			{
				CardGrid->SetColumnFill(ColumnIndex, 1.0f);
			}
		}
	}
}

void UTLWPileScreenWidget::ClearGrid()
{
	if (CardGrid != nullptr)
	{
		CardGrid->ClearChildren();
	}
}

TSubclassOf<UTLWCardWidget> UTLWPileScreenWidget::ResolveCardClass()
{
	if (CardWidgetClass == nullptr)
	{
		CardWidgetClass = LoadClass<UTLWCardWidget>(nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
	}
	return CardWidgetClass;
}

void UTLWPileCardEntry::HandleClicked(UTLWCardWidget* Card)
{
	if (UTLWPileScreenWidget* Widget = Owner.Get())
	{
		Widget->NotifyCardClicked(CardIndex);
	}
}

void UTLWPileScreenWidget::BeginSelectMode(int32 InMaxSelect, const FText& InTitle)
{
	bSelecting = true;
	MaxSelect = FMath::Max(1, InMaxSelect);
	SelectTitle = InTitle;
	SelectedIndices.Reset();

	if (TitleLabel != nullptr && !InTitle.IsEmpty())
	{
		TitleLabel->SetText(InTitle);
	}
	if (ConfirmButton != nullptr)
	{
		ConfirmButton->SetVisibility(ESlateVisibility::Visible);
		ConfirmButton->OnClicked.RemoveDynamic(this, &UTLWPileScreenWidget::HandleConfirmClicked);
		ConfirmButton->OnClicked.AddDynamic(this, &UTLWPileScreenWidget::HandleConfirmClicked);
	}
	RefreshConfirmState();
}

void UTLWPileScreenWidget::EndSelectMode()
{
	bSelecting = false;
	SelectedIndices.Reset();
	if (ConfirmButton != nullptr)
	{
		ConfirmButton->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshSelectionVisuals();
}

void UTLWPileScreenWidget::HandleCardClicked(int32 CardIndex)
{
	if (!bSelecting)
	{
		return;
	}

	if (SelectedIndices.Contains(CardIndex))
	{
		SelectedIndices.Remove(CardIndex);
	}
	else if (SelectedIndices.Num() < MaxSelect)
	{
		SelectedIndices.Add(CardIndex);
	}
	else if (MaxSelect == 1)
	{
		// 单选：再点一张就换选它
		SelectedIndices.Reset();
		SelectedIndices.Add(CardIndex);
	}

	RefreshSelectionVisuals();
	RefreshConfirmState();
}

void UTLWPileScreenWidget::RefreshSelectionVisuals()
{
	for (int32 Index = 0; Index < CardEntries.Num(); ++Index)
	{
		UTLWPileCardEntry* Entry = CardEntries[Index];
		if (Entry == nullptr || CardGrid == nullptr)
		{
			continue;
		}

		if (UWidget* CardWidget = CardGrid->GetChildAt(Entry->CardIndex))
		{
			if (UTLWCardWidget* Card = Cast<UTLWCardWidget>(CardWidget))
			{
				Card->SetSelected(bSelecting && SelectedIndices.Contains(Entry->CardIndex));
			}
		}
	}
}

void UTLWPileScreenWidget::RefreshConfirmState()
{
	if (ConfirmButton != nullptr)
	{
		ConfirmButton->SetIsEnabled(SelectedIndices.Num() > 0);
	}
}

void UTLWPileScreenWidget::HandleConfirmClicked()
{
	if (!bSelecting || SelectedIndices.Num() == 0)
	{
		return;
	}

	OnSelectionConfirmed.Broadcast(SelectedIndices);
}

void UTLWPileScreenWidget::ShowCards(const TArray<FTLWPileCardView>& Cards)
{
	DisplayedCount = Cards.Num();
	CardEntries.Reset();
	EnsureGrid();
	ClearGrid();

	if (CardGrid == nullptr)
	{
		return;
	}

	const TSubclassOf<UTLWCardWidget> WidgetClass = ResolveCardClass();
	if (WidgetClass == nullptr)
	{
		return;
	}

	const int32 PerRow = FMath::Max(1, CardsPerRow);
	const int32 Columns = FMath::Max(PerRow, CardGrid->GetChildrenCount() > 0 ? PerRow : PerRow);
	for (int32 ColumnIndex = 0; ColumnIndex < Columns; ++ColumnIndex)
	{
		CardGrid->SetColumnFill(ColumnIndex, 1.0f);
	}
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		UTLWCardWidget* Card = CreateWidget<UTLWCardWidget>(GetOwningPlayer(), WidgetClass);
		if (Card == nullptr)
		{
			continue;
		}

		const FTLWPileCardView& Data = Cards[Index];
		Card->SetCardData(Data.Name, Data.Cost, Data.Attack, Data.Health, Data.Shield, Data.Description, Data.bIsMinion);
		Card->bDraggable = false;

		if (bSelecting)
		{
			// 选牌模式：卡面可点，点中会被放大变绿
			Card->SetClickable(true);
			UTLWPileCardEntry* Entry = NewObject<UTLWPileCardEntry>(this);
			Entry->CardIndex = Index;
			Entry->Owner = this;
			CardEntries.Add(Entry);
			Card->OnCardClicked.AddDynamic(Entry, &UTLWPileCardEntry::HandleClicked);
		}
		else
		{
			Card->SetClickable(false);
		}

		if (UGridSlot* GridSlot = CardGrid->AddChildToGrid(Card, Index / PerRow, Index % PerRow))
		{
			GridSlot->SetPadding(FMargin(CardPadding));
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}