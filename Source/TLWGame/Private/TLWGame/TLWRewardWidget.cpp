#include "TLWGame/TLWRewardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "TLWGame/TLWCardWidget.h"

// —————————————————————— 一级：奖励列表 ——————————————————————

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

	if (OfferButton0 == nullptr || ContinueButton == nullptr)
	{
		// WBP 里缺控件时自建；根不是 CanvasPanel 就先包一层，保证一定画得出来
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

			auto MakeButton = [this, Column](const FName& Name, const FText& Label)
			{
				UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
				UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				Text->SetText(Label);
				Text->SetJustification(ETextJustify::Center);
				FSlateFontInfo Font = Text->GetFont();
				Font.Size = 24;
				Text->SetFont(Font);
				Button->AddChild(Text);
				if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Button))
				{
					BoxSlot->SetHorizontalAlignment(HAlign_Center);
					BoxSlot->SetPadding(FMargin(0.0f, 8.0f));
				}
				return Button;
			};

			if (OfferButton0 == nullptr) { OfferButton0 = MakeButton(TEXT("OfferButton0"), FText::FromString(TEXT("卡牌奖励 1"))); }
			if (OfferButton1 == nullptr) { OfferButton1 = MakeButton(TEXT("OfferButton1"), FText::FromString(TEXT("卡牌奖励 2"))); }
			if (RemoveButton == nullptr) { RemoveButton = MakeButton(TEXT("RemoveButton"), FText::FromString(TEXT("删除一张牌"))); }
			if (ContinueButton == nullptr) { ContinueButton = MakeButton(TEXT("ContinueButton"), FText::FromString(TEXT("继续"))); }
		}
	}

	// 绑定（幂等）
	if (OfferButton0 != nullptr)
	{
		OfferButton0->OnClicked.RemoveDynamic(this, &UTLWRewardWidget::HandleOfferButton0);
		OfferButton0->OnClicked.AddDynamic(this, &UTLWRewardWidget::HandleOfferButton0);
	}
	if (OfferButton1 != nullptr)
	{
		OfferButton1->OnClicked.RemoveDynamic(this, &UTLWRewardWidget::HandleOfferButton1);
		OfferButton1->OnClicked.AddDynamic(this, &UTLWRewardWidget::HandleOfferButton1);
	}
	if (RemoveButton != nullptr)
	{
		RemoveButton->OnClicked.RemoveDynamic(this, &UTLWRewardWidget::HandleRemoveButton);
		RemoveButton->OnClicked.AddDynamic(this, &UTLWRewardWidget::HandleRemoveButton);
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
	RefreshState();
}

void UTLWRewardWidget::RefreshState()
{
	UTextBlock* Title = RewardText != nullptr ? RewardText.Get() : TitleText.Get();
	if (Title != nullptr)
	{
		Title->SetText(CachedView.Title);
	}

	if (OfferButton0 != nullptr)
	{
		OfferButton0->SetIsEnabled(!CachedView.OfferUsed.IsValidIndex(0) ? true : !CachedView.OfferUsed[0]);
	}
	if (OfferButton1 != nullptr)
	{
		OfferButton1->SetIsEnabled(!CachedView.OfferUsed.IsValidIndex(1) ? true : !CachedView.OfferUsed[1]);
	}
	if (RemoveButton != nullptr)
	{
		RemoveButton->SetIsEnabled(CachedView.RemoveRemaining > 0);
	}
}

void UTLWRewardWidget::HandleOfferButton0() { OnOpenCards.Broadcast(0); }
void UTLWRewardWidget::HandleOfferButton1() { OnOpenCards.Broadcast(1); }
void UTLWRewardWidget::HandleRemoveButton() { OnOpenRemove.Broadcast(); }
void UTLWRewardWidget::HandleContinueClicked() { OnContinueRequested.Broadcast(); }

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

	// WBP 里真实挂在树上的那个优先（同名的幽灵控件绑上了也画不出来）
	if (RewardSelectBox != nullptr)
	{
		CardRow = RewardSelectBox;
	}
	if (DenyButton != nullptr)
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
			{
				FSlateFontInfo Font = TitleText->GetFont();
				Font.Size = 32;
				TitleText->SetFont(Font);
			}
			if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(TitleText))
			{
				BoxSlot->SetHorizontalAlignment(HAlign_Center);
				BoxSlot->SetPadding(FMargin(0.0f, 6.0f));
			}

			CardRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRow"));
			if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(CardRow))
			{
				BoxSlot->SetHorizontalAlignment(HAlign_Center);
			}

			BackButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BackButton"));
			UTextBlock* BackLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BackLabel->SetText(FText::FromString(TEXT("返回")));
			BackLabel->SetJustification(ETextJustify::Center);
			{
				FSlateFontInfo Font = BackLabel->GetFont();
				Font.Size = 20;
				BackLabel->SetFont(Font);
			}
			BackButton->AddChild(BackLabel);
			if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(BackButton))
			{
				BoxSlot->SetHorizontalAlignment(HAlign_Center);
				BoxSlot->SetPadding(FMargin(0.0f, 16.0f));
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

	// 两端各放一个自动填充的空白，中间三张卡按 Auto 宽排 → 整组水平居中
	auto AddSpacer = [this]()
	{
		USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		if (UHorizontalBoxSlot* SpacerSlot = CardRow->AddChildToHorizontalBox(Spacer))
		{
			SpacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	};
	AddSpacer();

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
			// 不参与拉伸（Auto 宽），卡与卡之间留固定间距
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

	AddSpacer();
}

void UTLWSelectRewardWidget::HandleBackClicked()
{
	OnBackRequested.Broadcast();
}