#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 5：能量不足、路已被占用、手牌已满时，非法出牌被拒绝（第 11 节第 5 条）。
 * TODO(第 1 天): 三种非法各断言 FPlayValidator::Validate 的返回原因，并断言状态未被改动。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_05_PlayValidation, "ThreeLaneWager.Day1.05_PlayValidation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_05_PlayValidation::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("骨架：等待第 1 天规则核心实现"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
