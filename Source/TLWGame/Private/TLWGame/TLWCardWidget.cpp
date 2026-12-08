#include "TLWGame/TLWCardWidget.h"

#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "TLWGame/TLWHandWidget.h"

UTLWHandWidget* UTLWCardWidget::FindHandWidget() const
{
	return OwningHand;
}

FVector2D UTLWCardWidget::ToHandPanelPosition(const FPointerEvent& InMouseEvent) const
{
	UTLWHandWidget* Hand = FindHandWidget();
	if (Hand == nullptr)
	{
		return FVector2D::ZeroVector;
	}

	const FGeometry& HandGeometry = Hand->GetCachedGeometry();
	const FVector2D Local = HandGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D Size = HandGeometry.GetLocalSize();

	// 手牌面板里的卡槽锚点/对齐都是 (0.5, 1)，所以位置是相对「面板底边中点」
	return FVector2D(Local.X - Size.X * 0.5f, Local.Y - Size.Y);
}

FReply UTLWCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	OnCardClicked.Broadcast(this);

	if (!bDraggable)
	{
		return FReply::Handled();
	}

	// 捕获鼠标：即使指针移出卡牌矩形，也能继续收到 Move/Up
	bMouseCaptured = true;
	PressScreenPosition = InMouseEvent.GetScreenSpacePosition();
	if (UTLWHandWidget* Hand = FindHandWidget())
	{
		Hand->NotifyDragBegan(this, ToHandPanelPosition(InMouseEvent));
	}
	return FReply::Handled().CaptureMouse(GetCachedWidget().ToSharedRef());
}

FReply UTLWCardWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bMouseCaptured)
	{
		if (UTLWHandWidget* Hand = FindHandWidget())
		{
			Hand->NotifyDragUpdated(this, ToHandPanelPosition(InMouseEvent));
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UTLWCardWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bMouseCaptured || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}

	bMouseCaptured = false;
	if (UTLWHandWidget* Hand = FindHandWidget())
	{
		Hand->NotifyDragEnded(this, ToHandPanelPosition(InMouseEvent), false);
	}
	return FReply::Handled().ReleaseMouseCapture();
}

void UTLWCardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (bDraggable)
	{
		if (UTLWHandWidget* Hand = FindHandWidget())
		{
			Hand->NotifyCardHovered(this, true);
		}
	}
}

void UTLWCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (bDraggable && !bMouseCaptured)
	{
		if (UTLWHandWidget* Hand = FindHandWidget())
		{
			Hand->NotifyCardHovered(this, false);
		}
	}
}

void UTLWCardWidget::ApplyText(UTextBlock* Target, const FText& Text) const
{
	if (Target != nullptr)
	{
		Target->SetText(Text);
	}
}

void UTLWCardWidget::SetCardData(const FText& InName, int32 InCost, int32 InAttack, int32 InHealth, int32 InShield, const FText& InDescription)
{
	DisplayName = InName;
	DisplayCost = InCost;

	ApplyText(CardName, InName);
	ApplyText(CardCost, FText::AsNumber(InCost));
	ApplyText(CardAttack, FText::AsNumber(InAttack));
	ApplyText(CardHealth, FText::AsNumber(InHealth));

	// 护盾按卡面约定显示为 +N；为 0 时不占版面
	ApplyText(CardShield, (InShield > 0)
		? FText::Format(FText::FromString(TEXT("+{0}")), FText::AsNumber(InShield))
		: FText::GetEmpty());

	ApplyText(CardDiscription, InDescription);
}

void UTLWCardWidget::SetEmpty()
{
	DisplayName = FText::GetEmpty();
	DisplayCost = 0;
	ApplyText(CardName, FText::FromString(TEXT("—")));
	ApplyText(CardCost, FText::GetEmpty());
	ApplyText(CardAttack, FText::GetEmpty());
	ApplyText(CardHealth, FText::GetEmpty());
	ApplyText(CardShield, FText::GetEmpty());
	ApplyText(CardDiscription, FText::GetEmpty());
}

void UTLWCardWidget::SetFromDefinition(const TLW::FCardDefinition& Definition, int32 InAttack, int32 InHealth, int32 InShield)
{
	SetCardData(Definition.DisplayName, Definition.Cost, InAttack, InHealth, InShield, Definition.RulesText);
}
