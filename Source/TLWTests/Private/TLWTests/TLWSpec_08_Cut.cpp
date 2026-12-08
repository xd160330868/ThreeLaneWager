#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWOpponentRules.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 8：庄家【抽成】使玩家空路造成的刻度推动量翻倍（第 6.3 节）——翻的是推动量，不是伤害。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_08_Cut, "ThreeLaneWager.Day2.08_Cut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_08_Cut::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：卡牌数值来自 AttributeSet，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	FCutRule Rule;
	FCombatState Probe;
	TestEqual(TEXT("玩家空路推 3 → 6"), Rule.ModifyEmptyLaneScalePush(Probe, EFaction::Player, 3), 6);
	TestEqual(TEXT("对手空路不受影响"), Rule.ModifyEmptyLaneScalePush(Probe, EFaction::Opponent, 3), 3);
	TestEqual(TEXT("0 推动仍是 0"), Rule.ModifyEmptyLaneScalePush(Probe, EFaction::Player, 0), 0);

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 11, &StatsFactory);
	State.SetPhase(EMatchPhase::AttackPhase);
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Charger"), 1, 3, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Overflow"), 2, 3, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("Wall"), 1, 1, 2), &StatsFactory);

	const FAttackPhaseResult Phase = FAttackResolver::ResolveAttackPhase(State, EFaction::Player, &Rule);
	TestEqual(TEXT("两路各一刀"), Phase.Steps.Num(), 2);
	if (Phase.Steps.Num() < 2)
	{
		AddError(TEXT("攻击阶段记录不足两条"));
		return false;
	}

	TestEqual(TEXT("空路：3 × 2 = 6 格"), Phase.Steps[0].ScalePush, 6);
	TestEqual(TEXT("有对位：溢出 1 格不翻倍"), Phase.Steps[1].ScalePush, 1);
	TestEqual(TEXT("总计 7 格"), Phase.TotalScalePush, 7);
	TestEqual(TEXT("刻度值 7"), State.GetScale().GetValue(), 7);
	TestTrue(TEXT("对位被击杀"), Phase.Steps[1].bVictimDied);

	// 同一局面不装钩子：空路只推 3 格，证明翻倍只来自【抽成】
	FCombatState Plain;
	Plain.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 11, &StatsFactory);
	Plain.SetPhase(EMatchPhase::AttackPhase);
	Test::PlaceCard(Plain, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Charger"), 1, 3, 2), &StatsFactory);
	const FAttackPhaseResult NoHook = FAttackResolver::ResolveAttackPhase(Plain, EFaction::Player, nullptr);
	TestEqual(TEXT("不装钩子时空路只推 3 格"), NoHook.TotalScalePush, 3);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
