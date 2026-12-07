#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 2：伤害先扣护盾再扣生命；对位为空或打出溢出时，溢出量全额推动刻度秤（第 4 节第 4 步）。
 * TODO(第 1 天): 护盾 2 吃 3 点伤害 → 生命 −1、无溢出；空路攻击 → 全额进秤；
 *                护盾 1 + 生命 2 吃 5 点 → 溢出 2 推秤。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_02_DamageAndScale, "ThreeLaneWager.Day1.02_DamageAndScale", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_02_DamageAndScale::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("骨架：等待第 1 天规则核心实现"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
