#include "TLWGame/TLWSpeedButtonWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UTLWSpeedButtonWidget::RebuildWidget()
{
	// 必须在 Slate 控件树构建之前把兜底布局搭好
	EnsureLayout();
	return Super::RebuildWidget();
}

void UTLWSpeedButtonWidget::EnsureLayout()
{
	if (bLayoutBuilt || WidgetTree == nullptr)
	{
		return;
	}

	if (ActionButton == nullptr)
	{
		ActionButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ActionButton"));
	}

	if (ButtonLabel == nullptr)
	{
		ButtonLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ButtonLabel"));
		ButtonLabel->SetJustification(ETextJustify::Center);
		FSlateFontInfo Font = ButtonLabel->GetFont();
		Font.Size = 20;
		ButtonLabel->SetFont(Font);
		ButtonLabel->SetText(FText::FromString(TEXT("1x")));
	}

	if (ActionButton != nullptr && ActionButton->GetContent() == nullptr && ButtonLabel != nullptr)
	{
		ActionButton->AddChild(ButtonLabel);
	}

	if (WidgetTree->RootWidget == nullptr && ActionButton != nullptr)
	{
		WidgetTree->RootWidget = ActionButton;
	}

	if (ActionButton != nullptr)
	{
		ActionButton->OnClicked.RemoveDynamic(this, &UTLWSpeedButtonWidget::HandleClicked);
		ActionButton->OnClicked.AddDynamic(this, &UTLWSpeedButtonWidget::HandleClicked);
	}

	bLayoutBuilt = true;
}

void UTLWSpeedButtonWidget::EnsureWired()
{
	EnsureLayout();

	if (ActionButton != nullptr)
	{
		ActionButton->OnClicked.RemoveDynamic(this, &UTLWSpeedButtonWidget::HandleClicked);
		ActionButton->OnClicked.AddDynamic(this, &UTLWSpeedButtonWidget::HandleClicked);
	}
}

void UTLWSpeedButtonWidget::SetSpeedText(const FText& InText)
{
	if (ButtonLabel != nullptr)
	{
		ButtonLabel->SetText(InText);
	}
}

void UTLWSpeedButtonWidget::HandleClicked()
{
	UE_LOG(LogTemp, Display, TEXT("TLW 倍速：按钮被点"));
	OnSpeedClicked.Broadcast();
}
