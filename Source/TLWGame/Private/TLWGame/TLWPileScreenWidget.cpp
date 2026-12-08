#include "TLWGame/TLWPileScreenWidget.h"

#include "Components/Button.h"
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
		CardScroll = NewObject<UScrollBox>(PanelColumn);
		PanelColumn->AddChild(CardScroll);
		if (UCanvasPanelSlot* ScrollSlot = Cast<UCanvasPanelSlot>(CardScroll->Slot))
		{
			ScrollSlot->SetAnchors(FAnchors(0.5f, 0.0f));
			ScrollSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			ScrollSlot->SetOffsets(FMargin(0.0f, 100.0f, 1440.0f, 880.0f));
			ScrollSlot->SetZOrder(1);
		}
	}

	CardScroll->SetOrientation(EOrientation::Orient_Vertical);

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

void UTLWPileScreenWidget::ShowCards(const TArray<FTLWPileCardView>& Cards)
{
	DisplayedCount = Cards.Num();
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
		Card->SetVisibility(ESlateVisibility::HitTestInvisible);

		if (UGridSlot* GridSlot = CardGrid->AddChildToGrid(Card, Index / PerRow, Index % PerRow))
		{
			GridSlot->SetPadding(FMargin(CardPadding));
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}
