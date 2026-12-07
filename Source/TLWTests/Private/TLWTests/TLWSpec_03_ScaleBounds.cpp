#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWScale.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 3：指针到 ±10 立即结束本场且不越界（第 4 节：胜负、第 11 节第 3 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_03_ScaleBounds, "ThreeLaneWager.Day1.03_ScaleBounds", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_03_ScaleBounds::RunTest(const FString& Parameters)
{
	using namespace TLW;

	FScale Fresh;
	TestEqual(TEXT("初始刻度为 0"), Fresh.GetValue(), 0);
	TestTrue(TEXT("0 时未分胜负"), Fresh.GetWinner() == EMatchResult::InProgress);
	TestFalse(TEXT("0 时不算已判定"), Fresh.IsDecided());

	FScale PlayerWins;
	PlayerWins.SetValue(Rules::ScaleMax);
	TestTrue(TEXT("+10 判玩家胜"), PlayerWins.GetWinner() == EMatchResult::PlayerWon);
	TestTrue(TEXT("+10 算已判定"), PlayerWins.IsDecided());
	TestEqual(TEXT("+10 时再受 +3 实际生效 0 格"), PlayerWins.Push(EFaction::Player, 3), 0);
	TestEqual(TEXT("+10 时不越界"), PlayerWins.GetValue(), Rules::ScaleMax);

	FScale OpponentWins;
	OpponentWins.SetValue(Rules::ScaleMin + 2);
	TestEqual(TEXT("−8 推 −3 被端值截断为 2 格"), OpponentWins.Push(EFaction::Opponent, 3), 2);
	TestEqual(TEXT("刻度停在 −10"), OpponentWins.GetValue(), Rules::ScaleMin);
	TestTrue(TEXT("−10 判对手胜"), OpponentWins.GetWinner() == EMatchResult::OpponentWon);

	FScale OutOfRange;
	OutOfRange.SetValue(99);
	TestEqual(TEXT("越界的设值被夹到 +10"), OutOfRange.GetValue(), Rules::ScaleMax);
	OutOfRange.SetValue(-99);
	TestEqual(TEXT("越界的设值被夹到 −10"), OutOfRange.GetValue(), Rules::ScaleMin);

	FScale Mixed;
	Mixed.SetValue(3);
	TestEqual(TEXT("+3 再推 +2 生效 2 格"), Mixed.Push(EFaction::Player, 2), 2);
	TestEqual(TEXT("刻度到 5"), Mixed.GetValue(), 5);
	TestEqual(TEXT("5 再受对手推 2 生效 2 格"), Mixed.Push(EFaction::Opponent, 2), 2);
	TestEqual(TEXT("刻度回到 3"), Mixed.GetValue(), 3);
	TestTrue(TEXT("正负对称后仍未分胜负"), Mixed.GetWinner() == EMatchResult::InProgress);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
