#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWRulesConstants.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 输掉一场 = 本轮直接结束（第 8 节）。
 * 旧设计里「灭灯重打」已删除：玩家想重打只能读档回到本场开局，灯只会让规则更难解释。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_10_RunOver, "ThreeLaneWager.Day4.10_RunOver", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_10_RunOver::RunTest(const FString& Parameters)
{
	using namespace TLW;

	TArray<FName> Starter;
	Starter.Add(TEXT("A"));
	Starter.Add(TEXT("B"));

	// —— 1. 新开一轮：没输过，也就没结束 ——
	{
		FRunState Run;
		Run.StartNewRun(123, Starter);

		TestFalse(TEXT("刚开的新一轮没有结束"), Run.IsRunOver());
		TestFalse(TEXT("刚开的新一轮也没有通关"), Run.IsRunCleared());
		TestEqual(TEXT("从第 1 场开始"), Run.GetMatchIndex(), 0);
	}

	// —— 2. 输一场就结束本轮 ——
	{
		FRunState Run;
		Run.StartNewRun(123, Starter);

		TestTrue(TEXT("RegisterMatchLoss 返回「本轮结束」"), Run.RegisterMatchLoss());
		TestTrue(TEXT("输一场后本轮结束"), Run.IsRunOver());
		TestFalse(TEXT("输掉不等于通关"), Run.IsRunCleared());
	}

	// —— 3. 赢过一场再输：依然是本轮结束 ——
	{
		FRunState Run;
		Run.StartNewRun(123, Starter);

		TestTrue(TEXT("第 1 场胜利后还有下一场"), Run.RegisterMatchWin());
		TestFalse(TEXT("赢一场不算结束"), Run.IsRunOver());

		Run.RegisterMatchLoss();
		TestTrue(TEXT("之后输一场就结束"), Run.IsRunOver());
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
