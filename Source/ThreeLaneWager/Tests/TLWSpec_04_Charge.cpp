#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 4：冲锋牌进场当回合可攻击，非冲锋牌要等到下一个自己的回合（第 4 节：冲锋）。
 * TODO(第 1 天): 同一回合放一张冲锋 + 一张非冲锋，结束回合，断言只有冲锋牌造成伤害；
 *                过一个完整轮回后非冲锋牌可攻击。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_04_Charge, "ThreeLaneWager.Day1.04_Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_04_Charge::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("骨架：等待第 1 天规则核心实现"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
