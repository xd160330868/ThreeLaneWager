#include "TLWGame/TLWActionButtonWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UTLWActionButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ActionButton != nullptr)
	{
		ActionButton->OnClicked.RemoveDynamic(this, &UTLWActionButtonWidget::HandleClicked);
		ActionButton->OnClicked.AddDynamic(this, &UTLWActionButtonWidget::HandleClicked);
	}
}

void UTLWActionButtonWidget::HandleClicked()
{
	OnActionClicked.Broadcast();
}

void UTLWActionButtonWidget::SetLabel(const FText& InLabel)
{
	if (ButtonLabel != nullptr)
	{
		ButtonLabel->SetText(InLabel);
	}
}

void UTLWActionButtonWidget::SetInteractable(bool bInteractable)
{
	if (ActionButton != nullptr)
	{
		ActionButton->SetIsEnabled(bInteractable);
	}
}
