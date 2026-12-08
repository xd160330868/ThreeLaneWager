#include "TLWGame/TLWPileScreenWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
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

void UTLWPileScreenWidget::ClearList()
{
	if (CardList != nullptr)
	{
		CardList->ClearChildren();
	}
}

void UTLWPileScreenWidget::ShowCards(const TArray<FText>& CardLines, int32 TotalCount)
{
	DisplayedCount = TotalCount;
	if (CountLabel != nullptr)
	{
		CountLabel->SetText(FText::AsNumber(TotalCount));
	}
	if (EmptyHint != nullptr)
	{
		EmptyHint->SetVisibility(TotalCount > 0 ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	ClearList();
	if (CardList == nullptr)
	{
		return;
	}

	for (const FText& Line : CardLines)
	{
		UTextBlock* Row = NewObject<UTextBlock>(CardList);
		Row->SetText(Line);
		if (UVerticalBoxSlot* RowSlot = CardList->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(4.0f, 2.0f));
		}
	}
}
