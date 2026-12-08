#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWRules/TLWDamageResolver.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 2：伤害先扣护盾再扣生命；对位为空或打出溢出时，溢出量全额推动刻度秤（第 11 节第 2 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_02_DamageAndScale, "ThreeLaneWager.Day1.02_DamageAndScale", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_02_DamageAndScale::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：伤害结算的实现在 AttributeSet 里，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	{
		FCardInstance Card;
		Card.ResetForPlay(Test::MakeCard(TEXT("Shield2"), 3, 1, 6, false, 2), EFaction::Player, 1, &StatsFactory);

		const FDamageResult Hit3 = FDamageResolver::ApplyToCard(Card, 3);
		TestEqual(TEXT("护盾 2 吃掉 2 点"), Hit3.ShieldAbsorbed, 2);
		TestEqual(TEXT("生命只掉 1 点"), Hit3.HealthLost, 1);
		TestEqual(TEXT("无溢出"), Hit3.Overflow, 0);
		TestFalse(TEXT("未阵亡"), Hit3.bLethal);
		TestEqual(TEXT("剩余生命 5"), Card.GetHealth(), 5);
		TestEqual(TEXT("护盾耗尽为 0"), Card.GetShield(), 0);
	}

	{
		FCardInstance Card;
		Card.ResetForPlay(Test::MakeCard(TEXT("Frailty"), 1, 1, 2, false, 1), EFaction::Player, 2, &StatsFactory);

		const FDamageResult Hit5 = FDamageResolver::ApplyToCard(Card, 5);
		TestEqual(TEXT("护盾吃 1 点"), Hit5.ShieldAbsorbed, 1);
		TestEqual(TEXT("生命吃满 2 点"), Hit5.HealthLost, 2);
		TestEqual(TEXT("溢出 2 点"), Hit5.Overflow, 2);
		TestTrue(TEXT("被打死"), Hit5.bLethal);
		TestEqual(TEXT("生命归零"), Card.GetHealth(), 0);
	}

	{
		FCardInstance Card;
		Card.ResetForPlay(Test::MakeCard(TEXT("Tough"), 3, 3, 4, false, 0), EFaction::Player, 3, &StatsFactory);
		const FDamageResult Zero = FDamageResolver::ApplyToCard(Card, 0);
		TestEqual(TEXT("0 点伤害什么都不做"), Zero.Overflow + Zero.HealthLost + Zero.ShieldAbsorbed, 0);
		TestEqual(TEXT("生命不变"), Card.GetHealth(), 4);
	}

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 9, &StatsFactory);
	State.SetPhase(EMatchPhase::AttackPhase);

	// 左路空 → 全额推秤；中路 3 攻打 2/2 → 溢出 1；右路 4 攻打护盾 3 + 生命 3 → 溢出 1
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("P_Left"), 2, 4, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("P_Mid"), 2, 3, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("P_Right"), 3, 4, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("O_Mid"), 2, 2, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Opponent, ELane::Right, Test::MakeCard(TEXT("O_Right"), 3, 2, 3, false, 3), &StatsFactory);

	const FAttackPhaseResult Phase = FAttackResolver::ResolveAttackPhase(State, EFaction::Player);
	TestEqual(TEXT("三路都有结算记录"), Phase.Steps.Num(), 3);
	if (Phase.Steps.Num() < 3)
	{
		AddError(TEXT("攻击阶段结算记录不足三条"));
		return false;
	}
	TestEqual(TEXT("左路空路全额 4 格"), Phase.Steps[0].ScalePush, 4);
	TestEqual(TEXT("中路 3 攻打 2 血 → 溢出 1 格"), Phase.Steps[1].ScalePush, 1);
	TestTrue(TEXT("中路对位阵亡"), Phase.Steps[1].bVictimDied);
	TestEqual(TEXT("右路护盾 3 吃掉 3 点，剩 1 点打生命 → 无溢出"), Phase.Steps[2].ScalePush, 0);
	TestEqual(TEXT("刻度 = 4 + 1"), State.GetScale().GetValue(), 5);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
