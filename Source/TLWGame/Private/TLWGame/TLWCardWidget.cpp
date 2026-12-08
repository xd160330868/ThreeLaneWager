#include "TLWGame/TLWCardWidget.h"

#include "Components/TextBlock.h"

FReply UTLWCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnCardClicked.Broadcast(this);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UTLWCardWidget::ApplyText(UTextBlock* Target, const FText& Text) const
{
	if (Target != nullptr)
	{
		Target->SetText(Text);
	}
}

void UTLWCardWidget::SetCardData(const FText& InName, int32 InAttack, int32 InHealth, int32 InShield)
{
	DisplayName = InName;

	ApplyText(CardName, InName);
	ApplyText(CardAttack, FText::AsNumber(InAttack));
	ApplyText(CardHealth, FText::AsNumber(InHealth));

	// 护盾为 0 时不占版面
	ApplyText(CardShield, (InShield > 0)
		? FText::Format(FText::FromString(TEXT("盾{0}")), FText::AsNumber(InShield))
		: FText::GetEmpty());
}

void UTLWCardWidget::SetEmpty()
{
	DisplayName = FText::GetEmpty();
	ApplyText(CardName, FText::FromString(TEXT("—")));
	ApplyText(CardAttack, FText::GetEmpty());
	ApplyText(CardHealth, FText::GetEmpty());
	ApplyText(CardShield, FText::GetEmpty());
}

void UTLWCardWidget::SetFromDefinition(const TLW::FCardDefinition& Definition, int32 InAttack, int32 InHealth, int32 InShield)
{
	SetCardData(Definition.DisplayName, InAttack, InHealth, InShield);
}
