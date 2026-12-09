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
	// 滚动框只认 WBP 里建好的那个；代码不自建、不改它的锚点/ZOrder/尺寸
	UScrollBox* Scroll = CardBox != nullptr ? CardBox.Get() : CardScroll.Get();
	if (Scroll == nullptr || WidgetTree == nullptr)
	{
		return;
	}

	CardScroll = Scroll;

	// 滚动框自己不一定裁剪子项：不裁的话卡牌会从框底穿出去、一直画到屏幕底
	Scroll->SetClipping(EWidgetClipping::ClipToBounds);

	// 滚动框自身必须参与命中测试：
	// 它若不可命中，就只有 Visible 的子控件（卡牌）能收到事件——于是「只有压在卡上才滚得动、缝隙不滚、战斗查看时完全不滚」
	Scroll->SetVisibility(ESlateVisibility::Visible);

	// 滚轮由滚动框自己消费，不依赖子控件冒泡
	Scroll->SetConsumeMouseWheel(EConsumeMouseWheel::Always);

	// 网格必须真的落在这个滚动框里；旧的就丢掉重建
	if (GridSizer == nullptr || GridSizer->GetParent() != Scroll)
	{
		Scroll->ClearChildren();

		GridSizer = NewObject<USizeBox>(Scroll);
		Scroll->AddChild(GridSizer);

		// 内容宽度：CardsPerRow × (卡宽 + 两侧间距)，用最小宽度而不是写死宽度，容器更宽时也不会溢出
		const float ContentWidth = FMath::Max(1, CardsPerRow) * (CardWidth + 2.0f * CardPadding);
		GridSizer->SetMinDesiredWidth(ContentWidth);

		CardGrid = NewObject<UGridPanel>(GridSizer);
		GridSizer->AddChild(CardGrid);
	}

	if (CardGrid != nullptr)
	{
		const int32 Columns = FMath::Max(1, CardsPerRow);
		for (int32 ColumnIndex = 0; ColumnIndex < Columns; ++ColumnIndex)
		{
			CardGrid->SetColumnFill(ColumnIndex, 1.0f);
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