#include "TLWGame/TLWAimLayer.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"

FVector2D UTLWAimLayer::ScreenToLayerLocal(const FVector2D& ScreenPosition) const
{
	// 换算到视口坐标：视口原点与箭头图层原点一致（图层铺满视口），
	// 而图层几何的绝对原点在「视口内嵌于窗口」时会缺视口顶部那段偏移（箭头整体偏下的原因）。
	FVector2D PixelPosition = FVector2D::ZeroVector;
	FVector2D ViewportPosition = FVector2D::ZeroVector;
	USlateBlueprintLibrary::AbsoluteToViewport(this, ScreenPosition, PixelPosition, ViewportPosition);
	return ViewportPosition;
}

void UTLWAimLayer::BeginAim(const FVector2D& FromScreenPosition)
{
	bAiming = true;
	bLoggedGeometry = false;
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

	// 屏幕坐标（桌面绝对）→ 本层局部坐标
	const FVector2D LocalFrom = ScreenToLayerLocal(FromScreen);
	const FVector2D LocalTo = ScreenToLayerLocal(ToScreen);

	if (!bLoggedGeometry)
	{
		bLoggedGeometry = true;
		const FVector2D GeoPosition = AllottedGeometry.GetAbsolutePosition();
		const FVector2D GeoSize = AllottedGeometry.GetAbsoluteSize();
		UE_LOG(LogTemp, Display, TEXT("TLW 箭头：图层 abs=(%.0f,%.0f) size=(%.0f,%.0f) | 起点 abs=(%.0f,%.0f)→视口=(%.0f,%.0f) | 指针 abs=(%.0f,%.0f)→视口=(%.0f,%.0f)"),
			GeoPosition.X, GeoPosition.Y, GeoSize.X, GeoSize.Y,
			FromScreen.X, FromScreen.Y, LocalFrom.X, LocalFrom.Y,
			ToScreen.X, ToScreen.Y, LocalTo.X, LocalTo.Y);
	}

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
