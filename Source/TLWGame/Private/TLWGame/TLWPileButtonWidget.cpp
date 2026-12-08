#include "TLWGame/TLWPileButtonWidget.h"

#include "Components/TextBlock.h"

void UTLWPileButtonWidget::SetCount(int32 InCount)
{
	Count = FMath::Max(0, InCount);
	if (CountLabel != nullptr)
	{
		CountLabel->SetText(FText::AsNumber(Count));
	}
}
