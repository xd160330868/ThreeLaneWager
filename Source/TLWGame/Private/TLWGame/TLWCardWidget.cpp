#include "TLWGame/TLWCardWidget.h"

#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "InputCoreTypes.h"
#include "TLWGame/TLWHandWidget.h"

void UTLWCardWidget::PlayLungeTowards(const FVector2D& Direction, float Distance, float Duration)
{
	LungeOffset = Direction.GetSafeNormal() * Distance;
	LungeDuration = FMath::Max(0.05f, Duration);
	LungeTimeLeft = LungeDuration;
}

void UTLWCardWidget::PlaySummonSlideIn(const FVector2D& FromOffset, float Duration)
{
	SlideFrom = FromOffset;
	SlideDuration = FMath::Max(0.05f, Duration);
	SlideTimeLeft = SlideDuration;

	// 第一帧就摆在起点，否则会先出现在槽位上再跳回去
	FWidgetTransform Transform = GetRenderTransform();
	Transform.Translation = SlideFrom;
	SetRenderTransform(Transform);
}

void UTLWCardWidget::PlayHitFlash(float Duration)
{
	if (CardFrame != nullptr && FlashTimeLeft < 0.0f)
	{
		CardFrameBaseColor = CardFrame->GetBrushColor();
	}
	FlashDuration = FMath::Max(0.05f, Duration);
	FlashTimeLeft = FlashDuration;
}

void UTLWCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 位移：前冲（正弦弧）与入场滑入（缓出）可以叠加
	FVector2D TotalTranslation = FVector2D::ZeroVector;
	bool bTransformDirty = false;

	if (LungeTimeLeft > 0.0f)
	{
		LungeTimeLeft -= InDeltaTime;
		const float Alpha = FMath::Clamp(1.0f - LungeTimeLeft / LungeDuration, 0.0f, 1.0f);
		TotalTranslation += LungeOffset * FMath::Sin(Alpha * PI);
		bTransformDirty = true;
		if (LungeTimeLeft <= 0.0f)
		{
			LungeTimeLeft = -1.0f;
		}
	}

	if (SlideTimeLeft > 0.0f)
	{
		SlideTimeLeft -= InDeltaTime;
		const float Alpha = FMath::Clamp(1.0f - SlideTimeLeft / SlideDuration, 0.0f, 1.0f);
		// 缓出：一开始快、贴近槽位时慢下来
		const float Ease = 1.0f - FMath::Pow(1.0f - Alpha, 3.0f);
		TotalTranslation += SlideFrom * (1.0f - Ease);
		bTransformDirty = true;
		if (SlideTimeLeft <= 0.0f)
		{
			SlideTimeLeft = -1.0f;
		}
	}

	if (bTransformDirty)
	{
		FWidgetTransform Transform = GetRenderTransform();
		Transform.Translation = TotalTranslation;
		SetRenderTransform(Transform);
	}

	// 受击闪红
	if (FlashTimeLeft > 0.0f)
	{
		FlashTimeLeft -= InDeltaTime;
		if (CardFrame != nullptr)
		{
			const float Alpha = FMath::Clamp(1.0f - FlashTimeLeft / FlashDuration, 0.0f, 1.0f);
			const float Intensity = FMath::Sin(Alpha * PI) * 0.45f;
			CardFrame->SetBrushColor(FLinearColor(
				FMath::Lerp(CardFrameBaseColor.R, 1.0f, Intensity),
				FMath::Lerp(CardFrameBaseColor.G, 0.25f, Intensity),
				FMath::Lerp(CardFrameBaseColor.B, 0.25f, Intensity),
				CardFrameBaseColor.A));

			if (FlashTimeLeft <= 0.0f)
			{
				CardFrame->SetBrushColor(CardFrameBaseColor);
			}
		}
		else
		{
			FlashTimeLeft = -1.0f;
		}
	}
}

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

void UTLWCardWidget::SetAttackCount(int32 Remaining, int32 MaxCount)
{
	if (AttackCount == nullptr)
	{
		return;
	}

	// 每剩一次画一个 ●；一次都没有就整块收起来，避免空占版面
	if (Remaining <= 0)
	{
		AttackCount->SetText(FText::GetEmpty());
		AttackCount->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	FString Dots;
	for (int32 Index = 0; Index < Remaining; ++Index)
	{
		Dots += TEXT("●");
	}

	AttackCount->SetText(FText::FromString(Dots));
	AttackCount->SetVisibility(ESlateVisibility::HitTestInvisible);
	AttackCount->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 1.0f, 0.45f, 1.0f)));
}

void UTLWCardWidget::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;

	// 放大一点点，尺度感比整块变色更容易被认出来
	FWidgetTransform Transform = GetRenderTransform();
	Transform.Scale = bSelected ? FVector2D(1.08f, 1.08f) : FVector2D(1.0f, 1.0f);
	SetRenderTransform(Transform);

	if (CardFrame != nullptr)
	{
		if (bSelected && !bSelectionTintApplied)
		{
			SelectedBaseColor = CardFrame->GetBrushColor();
			bSelectionTintApplied = true;
		}

		if (bSelected)
		{
			CardFrame->SetBrushColor(FLinearColor(
				SelectedBaseColor.R * 0.55f,
				FMath::Min(1.0f, SelectedBaseColor.G * 1.0f + 0.35f),
				SelectedBaseColor.B * 0.55f,
				SelectedBaseColor.A));
		}
		else if (bSelectionTintApplied)
		{
			CardFrame->SetBrushColor(SelectedBaseColor);
			bSelectionTintApplied = false;
		}
	}
}

void UTLWCardWidget::SetClickable(bool bInClickable)
{
	bClickable = bInClickable;
	// 不可点的卡（牌堆展示）保持穿透，避免挡住滚动与点击
	SetVisibility(bInClickable ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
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

void UTLWCardWidget::SetCardData(const FText& InName, int32 InCost, int32 InAttack, int32 InHealth, int32 InShield, const FText& InDescription, bool bInIsMinion)
{
	DisplayName = InName;
	DisplayCost = InCost;
	DisplayAttack = InAttack;
	bIsMinionCard = bInIsMinion;

	ApplyText(CardName, InName);
	ApplyText(CardCost, FText::AsNumber(InCost));

	// 法术牌没有攻/血：整块隐藏，不要让 0 占版面（控件会被复用，所以两种状态都要显式设置）
	const ESlateVisibility StatVisibility = bInIsMinion ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (CardAttack != nullptr) { CardAttack->SetVisibility(StatVisibility); }
	if (CardHealth != nullptr) { CardHealth->SetVisibility(StatVisibility); }

	ApplyText(CardAttack, FText::AsNumber(InAttack));
	ApplyText(CardHealth, FText::AsNumber(InHealth));

	// 护盾按卡面约定显示为 +N；为 0 时不占版面
	const bool bShowShield = bInIsMinion && InShield > 0;
	if (CardShield != nullptr)
	{
		CardShield->SetVisibility(bShowShield ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	ApplyText(CardShield, bShowShield
		? FText::Format(FText::FromString(TEXT("+{0}")), FText::AsNumber(InShield))
		: FText::GetEmpty());

	ApplyText(CardDiscription, InDescription);
}

void UTLWCardWidget::SetStats(int32 InAttack, int32 InHealth, int32 InShield)
{
	if (!bIsMinionCard)
	{
		return;
	}

	ApplyText(CardAttack, FText::FromString(FString::Printf(TEXT("%d"), InAttack)));
	ApplyText(CardHealth, FText::FromString(FString::Printf(TEXT("%d"), InHealth)));

	if (CardShield != nullptr)
	{
		if (InShield > 0)
		{
			CardShield->SetText(FText::FromString(FString::Printf(TEXT("+%d"), InShield)));
			CardShield->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			CardShield->SetText(FText::GetEmpty());
			CardShield->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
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

	// 空槽位不留任何数值块：卡位是复用的，只清文字会让旧的可见性状态漏出来
	if (CardAttack != nullptr) { CardAttack->SetVisibility(ESlateVisibility::Collapsed); }
	if (CardHealth != nullptr) { CardHealth->SetVisibility(ESlateVisibility::Collapsed); }
	if (CardShield != nullptr) { CardShield->SetVisibility(ESlateVisibility::Collapsed); }

	// 攻击次数指示也要清掉：否则随从死后这一格的 ● 会留在空槽位上
	if (AttackCount != nullptr)
	{
		AttackCount->SetText(FText::GetEmpty());
		AttackCount->SetVisibility(ESlateVisibility::Collapsed);
	}

	bIsMinionCard = true;
}

void UTLWCardWidget::SetFromDefinition(const TLW::FCardDefinition& Definition, int32 InAttack, int32 InHealth, int32 InShield)
{
	SetCardData(Definition.DisplayName, Definition.Cost, InAttack, InHealth, InShield, Definition.RulesText,
		Definition.Type == TLW::ECardType::Minion);
}
