#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 1：攻击按 左→中→右 结算，阵亡牌立即离场且不再攻击（第 4 节第 4 步）。
 * TODO(第 1 天): 构造 3 路对位各有一张牌，让中间一路的进攻方阵亡，断言它不再攻击右侧，
 *                并断言结算记录的顺序是 Left → Middle → Right。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_01_AttackOrder, "ThreeLaneWager.Day1.01_AttackOrder", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_01_AttackOrder::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("骨架：等待第 1 天规则核心实现"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
