#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWOpponentRules.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 7：屠夫【镐头】在对手回合计数为偶数时摧毁「攻击+生命」最高的一张，并列取最左（第 6.2 节）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_07_Pickaxe, "ThreeLaneWager.Day2.07_Pickaxe", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_07_Pickaxe::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：卡牌数值来自 AttributeSet，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	FPickaxeRule Rule;

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 1, &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("A"), 1, 1, 3), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("B"), 3, 3, 4), &StatsFactory);
	Test::PlaceCard(State, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("C"), 2, 2, 4), &StatsFactory);

	Rule.OnOpponentTurnEnd(State, 1);
	TestTrue(TEXT("第 1 个对手回合不触发"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);

	Rule.OnOpponentTurnEnd(State, 2);
	TestTrue(TEXT("第 2 个对手回合也不触发（改成每 3 回合）"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);

	Rule.OnOpponentTurnEnd(State, 3);
	TestTrue(TEXT("第 3 个对手回合摧毁攻击+生命最高的一张（中路 3+4=7）"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle) == nullptr);
	TestTrue(TEXT("其余两路不受影响"), State.GetBoard().GetCard(EFaction::Player, ELane::Left) != nullptr && State.GetBoard().GetCard(EFaction::Player, ELane::Right) != nullptr);

	FCombatState Tie;
	Tie.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 2, &StatsFactory);
	Test::PlaceCard(Tie, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Tie1"), 1, 2, 3), &StatsFactory);
	Test::PlaceCard(Tie, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Tie2"), 1, 1, 4), &StatsFactory);
	Rule.OnOpponentTurnEnd(Tie, 3);
	TestTrue(TEXT("并列（都是 5）取最左"), Tie.GetBoard().GetCard(EFaction::Player, ELane::Left) == nullptr);
	TestTrue(TEXT("并列时中路保留"), Tie.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);

	// 端到端：钩子挂在回合引擎上，第 2 个对手回合自然触发
	FCombatState Live;
	Live.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 3, &StatsFactory);
	FTurnEngine Engine(Live, &Rule);
	Engine.StartMatch();
	Test::PlaceCard(Live, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Big"), 3, 3, 4), &StatsFactory);

	Engine.EndTurn(EFaction::Player);
	Engine.EndTurn(EFaction::Opponent);
	TestEqual(TEXT("第 1 个对手回合结束：计数 1"), Live.GetOpponentTurnCount(), 1);
	TestTrue(TEXT("第 1 个对手回合不触发"), Live.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);

	Engine.EndTurn(EFaction::Player);
	Engine.EndTurn(EFaction::Opponent);
	TestEqual(TEXT("第 2 个对手回合结束：计数 2"), Live.GetOpponentTurnCount(), 2);
	TestTrue(TEXT("第 2 个对手回合不触发"), Live.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);

	Engine.EndTurn(EFaction::Player);
	Engine.EndTurn(EFaction::Opponent);
	TestEqual(TEXT("第 3 个对手回合结束：计数 3"), Live.GetOpponentTurnCount(), 3);
	TestTrue(TEXT("第 3 个对手回合触发并摧毁"), Live.GetBoard().GetCard(EFaction::Player, ELane::Middle) == nullptr);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
