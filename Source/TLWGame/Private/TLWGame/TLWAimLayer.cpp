#include "TLWGame/TLWAimLayer.h"

#include "Rendering/DrawElements.h"

void UTLWAimLayer::BeginAim(const FVector2D& FromScreenPosition)
{
	bAiming = true;
	FromScreen = FromScreenPosition;
	ToScreen = FromScreenPosition;
	bCurrentValid = false;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UTLWAimLayer::UpdateAim(const FVector2D& ToScreenPosition, bool bValid)
{
	ToScreen = ToScreenPosition;
	bCurrentValid = bValid;
}

void UTLWAimLayer::EndAim()
{
	bAiming = false;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UTLWAimLayer::GetAimState(FVector2D& OutFrom, FVector2D& OutTo, bool& bOutValid) const
{
	OutFrom = FromScreen;
	OutTo = ToScreen;
	bOutValid = bCurrentValid;
}

int32 UTLWAimLayer::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 ResultLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	if (!bAiming)
	{
		return ResultLayer;
	}

	// 屏幕坐标 → 本层局部坐标
	const FVector2D LocalFrom = AllottedGeometry.AbsoluteToLocal(FromScreen);
	const FVector2D LocalTo = AllottedGeometry.AbsoluteToLocal(ToScreen);

	const FLinearColor Color = bCurrentValid ? ValidColor : InvalidColor;
	const FVector2D Delta = LocalTo - LocalFrom;
	if (Delta.SizeSquared() < 4.0f)
	{
		return ResultLayer;
	}

	const FVector2D Direction = Delta.GetSafeNormal();
	const FVector2D Normal(-Direction.Y, Direction.X);
	const float HeadLength = 26.0f;
	const float HeadWidth = 14.0f;
	const FVector2D HeadBase = LocalTo - Direction * HeadLength;

	TArray<FVector2D> Shaft;
	Shaft.Add(LocalFrom);
	Shaft.Add(HeadBase);

	TArray<FVector2D> Head;
	Head.Add(LocalTo);
	Head.Add(HeadBase + Normal * HeadWidth);
	Head.Add(HeadBase - Normal * HeadWidth);
	Head.Add(LocalTo);

	const FPaintGeometry PaintGeometry = AllottedGeometry.ToPaintGeometry();
	FSlateDrawElement::MakeLines(OutDrawElements, ResultLayer + 1, PaintGeometry, Shaft, ESlateDrawEffect::None, Color, true, LineThickness);
	FSlateDrawElement::MakeLines(OutDrawElements, ResultLayer + 1, PaintGeometry, Head, ESlateDrawEffect::None, Color, true, LineThickness);

	return ResultLayer + 1;
}
