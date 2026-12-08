#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * GAS 阶段 2：规则层已经只认 ICardStats，这条用例验证「GAS 实现」与「规则用法」接得上：
 * 规则层拿到的是接口，背后读写的是 AttributeSet。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Gas_StatsPort, "ThreeLaneWager.GAS.02_StatsPort", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Gas_StatsPort::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FWorldFixture Fixture;
	if (!TestNotNull(TEXT("测试世界创建成功"), Fixture.Get()))
	{
		return false;
	}

	FGasStatsFactory Factory(Fixture.Get());

	const FCardDefinition Definition = Test::MakeCard(TEXT("Statue"), 3, 1, 6, false, 2);
	TSharedPtr<ICardStats> Stats = Factory.CreateStats(Definition);
	if (!TestTrue(TEXT("GAS 数值端口创建成功"), Stats.IsValid()))
	{
		return false;
	}

	TestEqual(TEXT("攻击来自 AttributeSet"), Stats->GetAttack(), 1);
	TestEqual(TEXT("生命来自 AttributeSet"), Stats->GetHealth(), 6);
	TestEqual(TEXT("护盾来自 AttributeSet"), Stats->GetShield(), 2);

	const FDamageOutcome Outcome = Stats->ApplyDamage(3);
	TestEqual(TEXT("护盾吸收 2"), Outcome.ShieldAbsorbed, 2);
	TestEqual(TEXT("生命损失 1"), Outcome.HealthLost, 1);
	TestEqual(TEXT("没有溢出"), Outcome.Overflow, 0);
	TestFalse(TEXT("没死"), Outcome.bLethal);
	TestEqual(TEXT("属性真的变了：生命 5"), Stats->GetHealth(), 5);
	TestEqual(TEXT("属性真的变了：护盾 0"), Stats->GetShield(), 0);

	Stats->AddAttack(2);
	TestEqual(TEXT("加攻打到 AttributeSet"), Stats->GetAttack(), 3);
	Stats->AddShield(3);
	TestEqual(TEXT("加盾打到 AttributeSet"), Stats->GetShield(), 3);

	// 规则层视角：FCardInstance 只拿接口，不知道背后是 GAS
	FCardInstance Card;
	Card.ResetForPlay(Definition, EFaction::Player, 42, &Factory);
	TestEqual(TEXT("卡实例的攻击走端口"), Card.GetAttack(), 1);
	TestEqual(TEXT("卡实例的生命走端口"), Card.GetHealth(), 6);
	TestTrue(TEXT("卡是活的"), Card.IsAlive());

	const FDamageOutcome LethalOutcome = Card.ApplyDamage(100);
	TestTrue(TEXT("致死结算"), LethalOutcome.bLethal);
	TestEqual(TEXT("溢出 = 100 − 护盾 2 − 生命 6"), LethalOutcome.Overflow, 92);
	TestFalse(TEXT("卡已死"), Card.IsAlive());
	TestEqual(TEXT("工厂为止生成了 2 张卡 Actor"), Factory.GetSpawnedCount(), 2);

	// 没有世界的纯 C++ 路径仍可用（规则测试走这条）
	FCardInstance PlainCard;
	PlainCard.ResetForPlay(Definition, EFaction::Player, 43, nullptr);
	TestEqual(TEXT("无工厂时回落到内存实现"), PlainCard.GetHealth(), 6);
	TestEqual(TEXT("内存实现的伤害同样先盾后血"), PlainCard.ApplyDamage(3).HealthLost, 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
