#include "TLWGame/TLWHandWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "TLWGame/TLWCardWidget.h"

void UTLWHandWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 没在 WBP 里指定卡牌类时，用工程里那张卡（路径与 GameMode 里的界面路径同一风格）
	if (CardWidgetClass == nullptr)
	{
		CardWidgetClass = LoadClass<UTLWCardWidget>(nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
	}

	RebuildCards();
}

void UTLWHandWidget::SetHandCards(const TArray<FTLWHandCardView>& InCards)
{
	const bool bCountChanged = (InCards.Num() != HandCards.Num());
	HandCards = InCards;

	if (bCountChanged || CardWidgets.Num() != HandCards.Num())
	{
		RebuildCards();
		return;
	}

	CardNeedsTarget.Reset();
	for (const FTLWHandCardView& View : HandCards)
	{
		CardNeedsTarget.Add(View.bNeedsTarget);
	}

	// 张数不变：只更新内容，避免拖拽中被销毁
	for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
	{
		if (CardWidgets[Index] != nullptr)
		{
			CardWidgets[Index]->SetCardData(HandCards[Index].Name, HandCards[Index].Cost, HandCards[Index].Attack,
				HandCards[Index].Health, HandCards[Index].Shield, HandCards[Index].Description, HandCards[Index].bIsMinion);
			CardWidgets[Index]->CardSlotIndex = HandCards[Index].HandIndex;
		}
	}
	ResetCardTransforms();
}

UTLWCardWidget* UTLWHandWidget::GetCardWidget(int32 Index) const
{
	return CardWidgets.IsValidIndex(Index) ? CardWidgets[Index].Get() : nullptr;
}

void UTLWHandWidget::RebuildCards()
{
	for (UTLWCardWidget* Old : CardWidgets)
	{
		if (Old != nullptr)
		{
			Old->RemoveFromParent();
		}
	}
	CardWidgets.Reset();
	CardNeedsTarget.Reset();
	for (const FTLWHandCardView& View : HandCards)
	{
		CardNeedsTarget.Add(View.bNeedsTarget);
	}

	if (CardWidgetClass == nullptr)
	{
		CardWidgetClass = LoadClass<UTLWCardWidget>(nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
	}

	if (CardCanvas == nullptr || CardWidgetClass == nullptr)
	{
		return;
	}

	for (int32 Index = 0; Index < HandCards.Num(); ++Index)
	{
		UTLWCardWidget* Card = CreateWidget<UTLWCardWidget>(GetOwningPlayer(), CardWidgetClass);
		if (Card == nullptr)
		{
			continue;
		}

		Card->OwningHand = this;
		Card->bDraggable = true;
		Card->CardSlotIndex = HandCards[Index].HandIndex;
		Card->SetCardData(HandCards[Index].Name, HandCards[Index].Cost, HandCards[Index].Attack,
			HandCards[Index].Health, HandCards[Index].Shield, HandCards[Index].Description, HandCards[Index].bIsMinion);
		Card->SetVisibility(ESlateVisibility::Visible);

		UCanvasPanelSlot* CardSlot = CardCanvas->AddChildToCanvas(Card);
		if (CardSlot != nullptr)
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 1.0f));
			CardSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			CardSlot->SetAutoSize(false);
			CardSlot->SetSize(FVector2D(LayoutParams.CardWidth, LayoutParams.CardHeight));
			CardSlot->SetZOrder(Index);
		}

		CardWidgets.Add(Card);
	}

	ResetCardTransforms();
}

void UTLWHandWidget::ResetCardTransforms()
{
	TLW::UI::ComputeFanLayout(HandCards.Num(), LayoutParams, BaseTransforms);
	CurrentTransforms = BaseTransforms;
	HoveredIndex = INDEX_NONE;

	for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
	{
		if (BaseTransforms.IsValidIndex(Index))
		{
			ApplyCardTransform(Index, BaseTransforms[Index], 1.0f);
		}
	}
}

FVector2D UTLWHandWidget::PanelCenterToLocal(const FVector2D& OffsetFromBottomCenter) const
{
	return OffsetFromBottomCenter;
}

FVector2D UTLWHandWidget::PanelToScreen(const FVector2D& PanelPosition) const
{
	const FGeometry& Geometry = GetCachedGeometry();
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D Local(PanelPosition.X + Size.X * 0.5f, PanelPosition.Y + Size.Y);
	return Geometry.LocalToAbsolute(Local);
}

void UTLWHandWidget::UpdateHoverZOrder()
{
	for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
	{
		UTLWCardWidget* Card = GetCardWidget(Index);
		if (Card == nullptr)
		{
			continue;
		}
		UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(Card->Slot);
		if (CardSlot == nullptr)
		{
			continue;
		}

		// 悬停/拖拽的那张浮到最上层，其余回到自己的序号（避免互相压住）
		int32 ZOrder = Index;
		if (Index == DraggingIndex)
		{
			ZOrder = 300;
		}
		else if (Index == HoveredIndex)
		{
			ZOrder = 200;
		}
		CardSlot->SetZOrder(ZOrder);
	}
}

void UTLWHandWidget::ApplyCardTransform(int32 Index, const FTLWFanCardTransform& Transform, float LerpAlpha)
{
	UTLWCardWidget* Card = GetCardWidget(Index);
	if (Card == nullptr)
	{
		return;
	}

	UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(Card->Slot);
	if (CardSlot == nullptr)
	{
		return;
	}

	// 插槽负责位置（相对面板底边中点），缩放与旋转交给 RenderTransform
	CardSlot->SetPosition(PanelCenterToLocal(Transform.Position));

	FWidgetTransform NewRenderTransform;
	NewRenderTransform.Translation = FVector2D::ZeroVector;
	NewRenderTransform.Scale = FVector2D(Transform.Scale, Transform.Scale);
	NewRenderTransform.Angle = Transform.AngleDegrees;
	Card->SetRenderTransform(NewRenderTransform);
	Card->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

void UTLWHandWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 目标位姿 → 当前位姿的平滑插值（不做瞬间跳变）
	const float Alpha = FMath::Clamp(InDeltaTime * 14.0f, 0.0f, 1.0f);
	for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
	{
		if (!BaseTransforms.IsValidIndex(Index))
		{
			continue;
		}

		FTLWFanCardTransform Target = BaseTransforms[Index];
		const bool bThisNeedsTarget = CardNeedsTarget.IsValidIndex(Index) ? CardNeedsTarget[Index] : false;

		if (Index == DraggingIndex)
		{
			// 需要选目标的牌：留在手牌原位并保持「悬停抬起」的观感，只有箭头跟随指针
			Target = bThisNeedsTarget
				? TLW::UI::MakeHoveredTransform(BaseTransforms[Index], LayoutParams)
				: BaseTransforms[Index];
		}
		else if (Index == HoveredIndex)
		{
			Target = TLW::UI::MakeHoveredTransform(BaseTransforms[Index], LayoutParams);
		}

		if (CurrentTransforms.IsValidIndex(Index))
		{
			FTLWFanCardTransform& Current = CurrentTransforms[Index];
			Current.Position = FMath::Lerp(Current.Position, Target.Position, Alpha);
			Current.AngleDegrees = FMath::Lerp(Current.AngleDegrees, Target.AngleDegrees, Alpha);
			Current.Scale = FMath::Lerp(Current.Scale, Target.Scale, Alpha);
			ApplyCardTransform(Index, Current, Alpha);
		}
	}

	// 只有「不需要目标」的牌才跟手；需要目标的牌留在原位（箭头代替它移动）
	const bool bDragFollowsPointer =
		DraggingIndex != INDEX_NONE && CardNeedsTarget.IsValidIndex(DraggingIndex) && !CardNeedsTarget[DraggingIndex];
	if (bDragFollowsPointer)
	{
		if (UTLWCardWidget* Dragged = GetCardWidget(DraggingIndex))
		{
			if (UCanvasPanelSlot* DraggedSlot = Cast<UCanvasPanelSlot>(Dragged->Slot))
			{
				// ZOrder 由 UpdateHoverZOrder 统一管，这里只跟手
				DraggedSlot->SetPosition(DragPosition);
			}
		}
	}
}

void UTLWHandWidget::NotifyCardHovered(UTLWCardWidget* Card, bool bHovered)
{
	if (Card == nullptr || IsDragging())
	{
		return;
	}
	const int32 Index = CardWidgets.IndexOfByKey(Card);
	if (bHovered)
	{
		HoveredIndex = Index;
	}
	else if (HoveredIndex == Index)
	{
		HoveredIndex = INDEX_NONE;
	}
	UpdateHoverZOrder();
}

void UTLWHandWidget::NotifyDragBegan(UTLWCardWidget* Card, const FVector2D& PanelPosition)
{
	const int32 Index = CardWidgets.IndexOfByKey(Card);
	if (Index == INDEX_NONE || !HandCards.IsValidIndex(Index))
	{
		return;
	}

	DraggingIndex = Index;
	HoveredIndex = INDEX_NONE;
	UpdateHoverZOrder();
	DragPosition = PanelPosition;

	// 箭头从卡牌中心出发：用控件几何取真实屏幕位置
	const FGeometry& CardGeometry = Card->GetCachedGeometry();
	const FVector2D CardScreenCenter = CardGeometry.LocalToAbsolute(CardGeometry.GetLocalSize() * 0.5f);
	OnDragBegan.Broadcast(HandCards[Index].HandIndex, CardScreenCenter);
}

void UTLWHandWidget::NotifyDragUpdated(UTLWCardWidget* Card, const FVector2D& PanelPosition)
{
	if (DraggingIndex == INDEX_NONE || !HandCards.IsValidIndex(DraggingIndex))
	{
		return;
	}
	DragPosition = PanelPosition;
	OnDragUpdated.Broadcast(HandCards[DraggingIndex].HandIndex, PanelToScreen(PanelPosition));
}

void UTLWHandWidget::NotifyDragEnded(UTLWCardWidget* Card, const FVector2D& PanelPosition, bool bCancelled)
{
	if (DraggingIndex == INDEX_NONE || !HandCards.IsValidIndex(DraggingIndex))
	{
		return;
	}

	const int32 HandIndex = HandCards[DraggingIndex].HandIndex;
	if (UTLWCardWidget* Dragged = GetCardWidget(DraggingIndex))
	{
		if (UCanvasPanelSlot* DraggedSlot = Cast<UCanvasPanelSlot>(Dragged->Slot))
		{
			DraggedSlot->SetZOrder(DraggingIndex);
		}
	}

	const FVector2D PointerScreen = PanelToScreen(PanelPosition);
	DraggingIndex = INDEX_NONE;
	DragPosition = FVector2D::ZeroVector;
	OnDragEnded.Broadcast(HandIndex, PointerScreen, bCancelled);
	ResetCardTransforms();
	UpdateHoverZOrder();
}
