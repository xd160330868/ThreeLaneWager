#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWGame/TLWUiFanLayout.h"

#if WITH_DEV_AUTOMATION_TESTS

/** 手牌扇形布局：居中对称、角度随张数展开、悬停抬升。 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Ui02_FanLayout, "ThreeLaneWager.UI.02_FanLayout", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Ui02_FanLayout::RunTest(const FString& Parameters)
{
	FTLWFanLayoutParams Params;
	Params.StepDegrees = 7.0f;
	Params.MaxSpreadDegrees = 42.0f;
	Params.Radius = 900.0f;
	Params.HoverLiftPx = 48.0f;
	Params.HoverScale = 1.08f;

	TArray<FTLWFanCardTransform> One;
	TLW::UI::ComputeFanLayout(1, Params, One);
	TestEqual(TEXT("单张只有一项"), One.Num(), 1);
	TestEqual(TEXT("单张角度为 0"), One[0].AngleDegrees, 0.0f);
	TestEqual(TEXT("单张在正中（x=0）"), static_cast<float>(One[0].Position.X), 0.0f);

	TArray<FTLWFanCardTransform> Four;
	TLW::UI::ComputeFanLayout(4, Params, Four);
	TestEqual(TEXT("四张张数正确"), Four.Num(), 4);
	TestEqual(TEXT("四张总张角 21 度 → 首张 −10.5"), Four[0].AngleDegrees, -10.5f);
	TestEqual(TEXT("四张末张 +10.5"), Four[3].AngleDegrees, 10.5f);
	TestTrue(TEXT("左右对称"), FMath::IsNearlyEqual(static_cast<float>(Four[0].Position.X), static_cast<float>(-Four[3].Position.X), 0.01f));
	TestTrue(TEXT("中间两张也对称"), FMath::IsNearlyEqual(static_cast<float>(Four[1].Position.X), static_cast<float>(-Four[2].Position.X), 0.01f));
	TestTrue(TEXT("位置从左到右递增"), Four[0].Position.X < Four[1].Position.X && Four[1].Position.X < Four[2].Position.X);
	TestTrue(TEXT("两侧比中间高（y 更小）"), Four[0].Position.Y < Four[1].Position.Y);

	TArray<FTLWFanCardTransform> Many;
	TLW::UI::ComputeFanLayout(10, Params, Many);
	TestEqual(TEXT("十张张数正确"), Many.Num(), 10);
	TestEqual(TEXT("总张角压在上限：首张 −21"), Many[0].AngleDegrees, -21.0f);
	TestEqual(TEXT("总张角压在上限：末张 +21"), Many[9].AngleDegrees, 21.0f);

	const FTLWFanCardTransform Hovered = TLW::UI::MakeHoveredTransform(Four[1], Params);
	TestEqual(TEXT("悬停抬高 48px"), Hovered.Position.Y, Four[1].Position.Y - 48.0f);
	TestEqual(TEXT("悬停放大 1.08"), Hovered.Scale, 1.08f);
	TestEqual(TEXT("悬停不改变角度"), Hovered.AngleDegrees, Four[1].AngleDegrees);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
