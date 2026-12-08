#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 1：攻击按 左→中→右 结算；阵亡牌立即离场，且不再参与之后的攻击（第 4 节第 4 步）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_01_AttackOrder, "ThreeLaneWager.Day1.01_AttackOrder", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_01_AttackOrder::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：卡牌数值来自 AttributeSet，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 1, &StatsFactory);
	State.SetPhase(EMatchPhase::AttackPhase);

	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("P_Left"), 1, 2, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("P_Mid"), 1, 2, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("P_Right"), 1, 2, 2), &StatsFactory);
	Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("O_Mid"), 1, 1, 1), &StatsFactory);
	Test::PlaceCard(State, EFaction::Opponent, ELane::Right, Test::MakeCard(TEXT("O_Right"), 1, 2, 3), &StatsFactory);

	const FAttackPhaseResult Phase = FAttackResolver::ResolveAttackPhase(State, EFaction::Player);

	TestEqual(TEXT("三路各结算一次"), Phase.Steps.Num(), 3);
	if (Phase.Steps.Num() < 3)
	{
		AddError(TEXT("攻击阶段没有按 左→中→右 结算出三条记录，后续断言跳过"));
		return false;
	}
	TestTrue(TEXT("第一刀是左路"), Phase.Steps[0].Lane == ELane::Left);
	TestTrue(TEXT("第二刀是中路"), Phase.Steps[1].Lane == ELane::Middle);
	TestTrue(TEXT("第三刀是右路"), Phase.Steps[2].Lane == ELane::Right);

	TestEqual(TEXT("左路对位为空：全额 2 格推秤"), Phase.Steps[0].ScalePush, 2);
	TestTrue(TEXT("中路打死对位"), Phase.Steps[1].bVictimDied);
	TestEqual(TEXT("中路溢出 1 格推秤"), Phase.Steps[1].ScalePush, 1);
	TestTrue(TEXT("阵亡牌立即离场，不等 Cleanup"), State.GetBoard().GetCard(EFaction::Opponent, ELane::Middle) == nullptr);
	TestEqual(TEXT("右路 2 攻打 3 血无溢出"), Phase.Steps[2].ScalePush, 0);
	TestFalse(TEXT("右路对位未被击杀"), Phase.Steps[2].bVictimDied);

	TestEqual(TEXT("本阶段累计推秤 = 2 + 1"), Phase.TotalScalePush, 3);
	TestEqual(TEXT("刻度值 = 3"), State.GetScale().GetValue(), 3);

	// 阵亡的牌不会在自己之后的攻击阶段出现
	const int32 DeadInstanceId = Phase.Steps[1].VictimInstanceId;
	const FAttackPhaseResult OpponentPhase = FAttackResolver::ResolveAttackPhase(State, EFaction::Opponent);
	TestEqual(TEXT("对手只剩右路一张能攻击"), OpponentPhase.Steps.Num(), 1);
	bool bDeadAttacked = false;
	for (const FAttackStep& Step : OpponentPhase.Steps)
	{
		if (Step.AttackerInstanceId == DeadInstanceId)
		{
			bDeadAttacked = true;
		}
	}
	TestFalse(TEXT("已阵亡的牌不再攻击"), bDeadAttacked);

	// 刻度到端值立即结束本场，剩余路不再结算
	FCombatState ClampState;
	ClampState.InitializeMatch(Rules::ScaleMax - 1, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 1, &StatsFactory);
	ClampState.SetPhase(EMatchPhase::AttackPhase);
	Test::PlaceCard(ClampState, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Big1"), 1, 3, 3), &StatsFactory);
	Test::PlaceCard(ClampState, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Big2"), 1, 3, 3), &StatsFactory);
	Test::PlaceCard(ClampState, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("Big3"), 1, 3, 3), &StatsFactory);

	const FAttackPhaseResult Clamped = FAttackResolver::ResolveAttackPhase(ClampState, EFaction::Player);
	TestEqual(TEXT("+9 推 3 → 只结算 1 路即到 +10"), Clamped.Steps.Num(), 1);
	if (Clamped.Steps.Num() < 1)
	{
		AddError(TEXT("端值截断的那一路没有结算记录"));
		return false;
	}
	TestEqual(TEXT("刻度停在 +10"), ClampState.GetScale().GetValue(), Rules::ScaleMax);
	TestTrue(TEXT("立即判玩家胜"), ClampState.GetResult() == EMatchResult::PlayerWon);
	TestTrue(TEXT("阶段进入 Finished"), ClampState.GetPhase() == EMatchPhase::Finished);

	// 证明确实走了 GAS：两个局面共 8 张卡都由工厂生成 Actor（不是静默回落到内存实现）
	TestEqual(TEXT("8 张卡的数值由 GAS 工厂生成"), StatsFactory.GetSpawnedCount(), 8);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
