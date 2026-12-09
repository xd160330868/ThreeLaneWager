#include "TLWGame/TLWRewardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "TLWGame/TLWCardWidget.h"

// —————————————————————— 一级：奖励列表（按钮由数据生成） ——————————————————————

void UTLWRewardItemEntry::HandleClicked()
{
	if (UTLWRewardWidget* Widget = Owner.Get())
	{
		Widget->OnItemChosen.Broadcast(ItemIndex);
	}
}

TSharedRef<SWidget> UTLWRewardWidget::RebuildWidget()
{
	EnsureLayout();
	return Super::RebuildWidget();
}

void UTLWRewardWidget::EnsureLayout()
{
	if (bLayoutBuilt || WidgetTree == nullptr)
	{
		return;
	}

	// 缺控件才自建；根不是画布时先包一层
	if (RewardBox == nullptr || ContinueButton == nullptr)
	{
		if (WidgetTree->RootWidget != nullptr && !WidgetTree->RootWidget->IsA(UCanvasPanel::StaticClass()))
		{
			UWidget* OldRoot = WidgetTree->RootWidget;
			UCanvasPanel* Wrapper = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RewardWrapper"));
			Wrapper->AddChild(OldRoot);
			WidgetTree->RootWidget = Wrapper;
		}

		if (WidgetTree->RootWidget == nullptr)
		{
			UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RewardRoot"));
			WidgetTree->RootWidget = Root;

			UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RewardColumn"));
			if (UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column))
			{
				ColumnSlot->SetAnchors(FAnchors(0.5f, 0.5f));
				ColumnSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				ColumnSlot->SetOffsets(FMargin(0.0f, 0.0f, 520.0f, 420.0f));
			}

			if (RewardBox == nullptr)
			{
				RewardBox = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("RewardBox"));
				if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(RewardBox))
				{
					BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
					BoxSlot->SetPadding(FMargin(0.0f, 10.0f));
				}
			}

			if (ContinueButton == nullptr)
			{
				ContinueButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ContinueButton"));
				UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				Label->SetText(FText::FromString(TEXT("继续")));
				Label->SetJustification(ETextJustify::Center);
				FSlateFontInfo Font = Label->GetFont();
				Font.Size = 26;
				Label->SetFont(Font);
				ContinueButton->AddChild(Label);
				if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(ContinueButton))
				{
					ButtonSlot->SetHorizontalAlignment(HAlign_Center);
					ButtonSlot->SetPadding(FMargin(0.0f, 10.0f));
				}
			}
		}
	}

	if (ContinueButton != nullptr)
	{
		ContinueButton->OnClicked.RemoveDynamic(this, &UTLWRewardWidget::HandleContinueClicked);
		ContinueButton->OnClicked.AddDynamic(this, &UTLWRewardWidget::HandleContinueClicked);
	}

	bLayoutBuilt = true;
}

void UTLWRewardWidget::ShowReward(const FTLWRewardView& View)
{
	CachedView = View;
	EnsureLayout();

	if (RewardText != nullptr)
	{
		RewardText->SetText(View.Title);
	}

	if (RewardBox == nullptr)
	{
		return;
	}

	// 按条目重建按钮：数量、文字、可用状态全部来自数据
	if (ItemColumn == nullptr || ItemColumn->GetParent() != RewardBox)
	{
		RewardBox->ClearChildren();
		ItemColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RewardItemColumn"));
		RewardBox->AddChild(ItemColumn);
	}

	ItemColumn->ClearChildren();
	ItemEntries.Reset();

	for (const FTLWRewardItem& Item : View.Items)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(Item.Label);
		Label->SetJustification(ETextJustify::Center);
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = 24;
		Label->SetFont(Font);
		Button->AddChild(Label);
		Button->SetIsEnabled(!Item.bUsed);

		// 上下各留 10，按钮之间不黏在一起
		if (UVerticalBoxSlot* ButtonSlot = ItemColumn->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.0f, 10.0f));
		}

		UTLWRewardItemEntry* Entry = NewObject<UTLWRewardItemEntry>(this);
		Entry->ItemIndex = Item.ItemIndex;
		Entry->Owner = this;
		ItemEntries.Add(Entry);
		Button->OnClicked.AddDynamic(Entry, &UTLWRewardItemEntry::HandleClicked);
	}
}

void UTLWRewardWidget::HandleContinueClicked()
{
	OnContinueRequested.Broadcast();
}

// —————————————————————— 二级：三选一 ——————————————————————

void UTLWSelectRewardEntry::HandleClicked(UTLWCardWidget* Card)
{
	if (UTLWSelectRewardWidget* Widget = Owner.Get())
	{
		Widget->OnCardChosen.Broadcast(ChoiceIndex);
	}
}

TSharedRef<SWidget> UTLWSelectRewardWidget::RebuildWidget()
{
	EnsureLayout();
	return Super::RebuildWidget();
}

TSubclassOf<UTLWCardWidget> UTLWSelectRewardWidget::ResolveCardClass()
{
	if (CardWidgetClass == nullptr)
	{
		CardWidgetClass = LoadClass<UTLWCardWidget>(nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
	}
	return CardWidgetClass;
}

void UTLWSelectRewardWidget::EnsureLayout()
{
	if (bLayoutBuilt || WidgetTree == nullptr)
	{
		return;
	}

	if (CardRow == nullptr && RewardSelectBox != nullptr)
	{
		CardRow = RewardSelectBox;
	}
	if (BackButton == nullptr && DenyButton != nullptr)
	{
		BackButton = DenyButton;
	}

	if (CardRow == nullptr)
	{
		if (WidgetTree->RootWidget == nullptr)
		{
			UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SelectRoot"));
			WidgetTree->RootWidget = Root;

			UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SelectColumn"));
			if (UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column))
			{
				ColumnSlot->SetAnchors(FAnchors(0.5f, 0.5f));
				ColumnSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				ColumnSlot->SetOffsets(FMargin(0.0f, 0.0f, 1100.0f, 620.0f));
			}

			TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
			TitleText->SetJustification(ETextJustify::Center);
			if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(TitleText))
			{
				TitleSlot->SetHorizontalAlignment(HAlign_Center);
				TitleSlot->SetPadding(FMargin(0.0f, 6.0f));
			}

			CardRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRow"));
			if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(CardRow))
			{
				RowSlot->SetHorizontalAlignment(HAlign_Center);
			}
		}
	}

	if (BackButton != nullptr)
	{
		BackButton->SetVisibility(ESlateVisibility::Visible);
		BackButton->OnClicked.RemoveDynamic(this, &UTLWSelectRewardWidget::HandleBackClicked);
		BackButton->OnClicked.AddDynamic(this, &UTLWSelectRewardWidget::HandleBackClicked);
	}

	bLayoutBuilt = true;
}

void UTLWSelectRewardWidget::ShowCards(const FText& InTitle, const TArray<FTLWPileCardView>& Cards)
{
	EnsureLayout();

	if (TitleText != nullptr && !InTitle.IsEmpty())
	{
		TitleText->SetText(InTitle);
	}
	if (CardRow == nullptr)
	{
		return;
	}

	CardRow->ClearChildren();
	CardEntries.Reset();

	const TSubclassOf<UTLWCardWidget> WidgetClass = ResolveCardClass();
	if (WidgetClass == nullptr)
	{
		return;
	}

	// 两端填充 + 卡牌 Auto 宽 → 整组居中
	USpacer* Left = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	if (UHorizontalBoxSlot* LeftSlot = CardRow->AddChildToHorizontalBox(Left))
	{
		LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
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
		Card->SetClickable(true);

		if (UHorizontalBoxSlot* CardSlot = CardRow->AddChildToHorizontalBox(Card))
		{
			CardSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			CardSlot->SetPadding(FMargin(36.0f, 12.0f));
			CardSlot->SetHorizontalAlignment(HAlign_Center);
			CardSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTLWSelectRewardEntry* Entry = NewObject<UTLWSelectRewardEntry>(this);
		Entry->ChoiceIndex = Index;
		Entry->Owner = this;
		CardEntries.Add(Entry);
		Card->OnCardClicked.AddDynamic(Entry, &UTLWSelectRewardEntry::HandleClicked);
	}

	USpacer* Right = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	if (UHorizontalBoxSlot* RightSlot = CardRow->AddChildToHorizontalBox(Right))
	{
		RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
}

void UTLWSelectRewardWidget::HandleBackClicked()
{
	OnBackRequested.Broadcast();
}
