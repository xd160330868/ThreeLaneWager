#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWRulesConstants.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 10：输掉一场灭一盏灯并重打该场；灯尽时本轮结束（第 8 节、第 11 节第 10 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_10_Lamps, "ThreeLaneWager.Day4.10_Lamps", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	TArray<FName> MakeStarterDeck()
	{
		TArray<FName> Deck;
		for (int32 Index = 0; Index < TLW::Rules::StarterDeckSize; ++Index)
		{
			Deck.Add(FName(*FString::Printf(TEXT("Starter%d"), Index)));
		}
		return Deck;
	}
}

bool FTLWSpec_10_Lamps::RunTest(const FString& Parameters)
{
	using namespace TLW;

	const TArray<FName> Starter = MakeStarterDeck();

	FRunState Run;
	Run.StartNewRun(1234, Starter);
	TestEqual(TEXT("重开从第 1 场开始"), Run.GetMatchIndex(), 0);
	TestEqual(TEXT("重开是 3 盏灯"), Run.GetLampsRemaining(), Rules::StartingLamps);
	TestEqual(TEXT("重开是原始 12 张牌组"), Run.GetPlayerDeck().Num(), Rules::StarterDeckSize);
	TestFalse(TEXT("开局没有失败"), Run.IsRunOver());

	TestFalse(TEXT("输一场还有灯：本轮继续"), Run.RegisterMatchLoss());
	TestEqual(TEXT("灭掉一盏灯"), Run.GetLampsRemaining(), Rules::StartingLamps - 1);
	TestEqual(TEXT("还是打这一场"), Run.GetMatchIndex(), 0);

	TestTrue(TEXT("赢了进入下一场"), Run.RegisterMatchWin());
	TestEqual(TEXT("场次推进到第 2 场"), Run.GetMatchIndex(), 1);
	TestEqual(TEXT("赢不灭灯"), Run.GetLampsRemaining(), Rules::StartingLamps - 1);

	TestTrue(TEXT("再赢进入第 3 场"), Run.RegisterMatchWin());
	TestEqual(TEXT("第 3 场"), Run.GetMatchIndex(), Rules::TotalMatches - 1);
	TestFalse(TEXT("打完第 3 场没有下一场"), Run.RegisterMatchWin());
	TestTrue(TEXT("通关标记"), Run.IsRunCleared());

	FRunState Dead;
	Dead.StartNewRun(7, Starter);
	TestFalse(TEXT("第 1 盏灯灭后继续"), Dead.RegisterMatchLoss());
	TestFalse(TEXT("第 2 盏灯灭后继续"), Dead.RegisterMatchLoss());
	TestTrue(TEXT("第 3 盏灯灭后本轮结束"), Dead.RegisterMatchLoss());
	TestTrue(TEXT("灯尽"), Dead.IsRunOver());
	TestEqual(TEXT("剩余灯为 0"), Dead.GetLampsRemaining(), 0);

	FRunState Grown;
	Grown.StartNewRun(9, Starter);
	Grown.AddRewardCard(TEXT("Sword"));
	TestEqual(TEXT("奖励入组后 13 张"), Grown.GetPlayerDeck().Num(), Rules::StarterDeckSize + 1);
	TestEqual(TEXT("奖励记入选牌记录"), Grown.GetTakenRewards().Num(), 1);
	while (Grown.GetPlayerDeck().Num() < Rules::DeckSizeLimit)
	{
		Grown.AddRewardCard(TEXT("Filler"));
	}
	Grown.AddRewardCard(TEXT("Overflow"));
	TestEqual(TEXT("牌组封顶 16 张"), Grown.GetPlayerDeck().Num(), Rules::DeckSizeLimit);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
