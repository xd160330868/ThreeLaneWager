#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 4：冲锋牌进场当回合可攻击，非冲锋牌要等到下一个自己的回合（第 4 节：冲锋）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_04_Charge, "ThreeLaneWager.Day1.04_Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_04_Charge::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：卡牌数值来自 AttributeSet，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 7, &StatsFactory);
	FTurnEngine Engine(State, nullptr);
	Engine.StartMatch();

	FCardInstance ChargeCard;
	ChargeCard.ResetForPlay(Test::MakeCard(TEXT("Charger"), 1, 2, 1, true), EFaction::Player, 501, &StatsFactory);
	State.GetFaction(EFaction::Player).Hand.AddCard(ChargeCard);

	FCardInstance VanillaCard;
	VanillaCard.ResetForPlay(Test::MakeCard(TEXT("Vanilla"), 1, 2, 3, false), EFaction::Player, 502, &StatsFactory);
	State.GetFaction(EFaction::Player).Hand.AddCard(VanillaCard);

	TestTrue(TEXT("冲锋牌可以落在左路"), Engine.TryPlayCard(EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::None);
	TestTrue(TEXT("非冲锋牌可以落在中路"), Engine.TryPlayCard(EFaction::Player, FPlayRequest(0, ELane::Middle)) == EPlayRejection::None);
	TestFalse(TEXT("冲锋牌进场即无召唤失调"), State.GetBoard().GetCard(EFaction::Player, ELane::Left)->bSummoningSick);
	TestTrue(TEXT("非冲锋牌进场带召唤失调"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle)->bSummoningSick);

	const FAttackPhaseResult FirstPhase = Engine.EndTurn(EFaction::Player);
	TestEqual(TEXT("进场当回合只有冲锋牌攻击"), FirstPhase.Steps.Num(), 1);
	if (FirstPhase.Steps.Num() < 1)
	{
		AddError(TEXT("冲锋牌进场当回合没有攻击"));
		return false;
	}
	TestTrue(TEXT("攻击的是冲锋牌所在的左路"), FirstPhase.Steps[0].Lane == ELane::Left);

	Engine.EndTurn(EFaction::Opponent);

	const FAttackPhaseResult SecondPhase = Engine.EndTurn(EFaction::Player);
	TestEqual(TEXT("下一个自己的回合两张牌都能攻击"), SecondPhase.Steps.Num(), 2);
	TestFalse(TEXT("非冲锋牌的召唤失调已被新回合清除"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle)->bSummoningSick);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
