#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWAiPolicy.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 9：固定局面 + 固定种子下，AI 决策结果稳定可复现（第 7 节、第 11 节第 9 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_09_AiDeterminism, "ThreeLaneWager.Day2.09_AiDeterminism", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	TLW::FCombatState MakeAiState(TLW::IMatchValueFactory* StatsFactory)
	{
		using namespace TLW;

		FCombatState State;
		State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 4, 99, StatsFactory);
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Opponent);

		FFactionState& Ai = State.GetFaction(EFaction::Opponent);
		Ai.SetEnergy(4);

		FCardInstance Charger;
		Charger.ResetForPlay(Test::MakeCard(TEXT("Charger"), 1, 2, 2, true), EFaction::Opponent, 901, StatsFactory);
		Ai.Hand.AddCard(Charger);

		FCardInstance Bruiser;
		Bruiser.ResetForPlay(Test::MakeCard(TEXT("Bruiser"), 3, 3, 4), EFaction::Opponent, 902, StatsFactory);
		Ai.Hand.AddCard(Bruiser);

		FCardInstance BoltCard;
		FCardDefinition BoltDefinition = Test::MakeCard(TEXT("Bolt"), 2, 0, 0);
		BoltDefinition.Type = ECardType::Spell;
		FCardEffect BoltEffect;
		BoltEffect.Kind = EEffectKind::DamageEnemyMinion;
		BoltEffect.Magnitude = 3;
		BoltEffect.TargetKind = ETargetKind::EnemyMinion;
		BoltDefinition.Effects.Add(BoltEffect);
		BoltCard.ResetForPlay(BoltDefinition, EFaction::Opponent, 903, StatsFactory);
		Ai.Hand.AddCard(BoltCard);

		Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("PlayerWall"), 1, 1, 4), StatsFactory);
		return State;
	}
}

bool FTLWSpec_09_AiDeterminism::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：卡牌数值来自 AttributeSet，规则层只管流程
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	const FCombatState State = MakeAiState(&StatsFactory);

	FAiWeights Weights;
	Weights.Aggression = 0.9f;
	Weights.EmptyLanePreference = 0.9f;
	Weights.BlockPreference = 0.2f;

	FPlayRequest First;
	FPlayRequest Second;
	TestTrue(TEXT("有合法出牌"), FAiPolicy::ChoosePlay(State, EFaction::Opponent, Weights, First));
	TestTrue(TEXT("再算一次仍有合法出牌"), FAiPolicy::ChoosePlay(State, EFaction::Opponent, Weights, Second));
	TestEqual(TEXT("同一局面两次决策落在同一张手牌"), First.HandIndex, Second.HandIndex);
	TestTrue(TEXT("同一局面两次决策落在同一条路"), First.Lane == Second.Lane);

	TArray<FPlayRequest> PlanA;
	TArray<FPlayRequest> PlanB;
	FAiPolicy::PlanTurn(State, EFaction::Opponent, Weights, PlanA);
	FAiPolicy::PlanTurn(State, EFaction::Opponent, Weights, PlanB);
	TestEqual(TEXT("整回合计划长度一致"), PlanA.Num(), PlanB.Num());
	bool bSamePlan = PlanA.Num() == PlanB.Num();
	for (int32 Index = 0; Index < PlanA.Num() && Index < PlanB.Num(); ++Index)
	{
		if (PlanA[Index].HandIndex != PlanB[Index].HandIndex || PlanA[Index].Lane != PlanB[Index].Lane)
		{
			bSamePlan = false;
		}
	}
	TestTrue(TEXT("整回合计划逐步一致（可复现）"), bSamePlan);
	TestTrue(TEXT("计划至少出一张牌"), PlanA.Num() >= 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
