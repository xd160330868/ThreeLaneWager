#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 可攻击判定（绿色边框的依据）：
 *   活着 + 没有召唤失调 + 本回合还有攻击次数
 * 攻击次数做成数据：AttacksPerTurn 默认 1，未来用 GE 改成 2 时判定自动跟随。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_21_AttackReady, "ThreeLaneWager.Day4.21_AttackReady", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_21_AttackReady::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// —— 1. 召唤失调 = 不能攻击 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Sick"), 2, 2, 2), nullptr, /*bReadyToAttack=*/false);

		const FCardInstance* Card = State.GetBoard().GetCard(EFaction::Player, ELane::Left);
		if (TestNotNull(TEXT("场上有牌"), Card))
		{
			TestFalse(TEXT("召唤失调时不可攻击"), Card->CanAttackNow());
		}
	}

	// —— 2. 就绪的随从可以攻击，攻击一次后不可再攻击（默认 1 次/回合） ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);
		Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Ready"), 1, 2, 3));

		FCardInstance* Card = State.GetBoard().GetCard(EFaction::Player, ELane::Left);
		if (TestNotNull(TEXT("就绪的牌在场上"), Card))
		{
			TestTrue(TEXT("就绪时可攻击"), Card->CanAttackNow());

			FAttackResolver::ResolveAttackPhase(State, EFaction::Player);

			TestFalse(TEXT("攻击一次后不可再攻击"), Card->CanAttackNow());
			TestEqual(TEXT("本回合已用 1 次攻击"), Card->AttacksUsedThisTurn, 1);
		}
	}

	// —— 3. 一回合两次：AttacksPerTurn = 2 时第一次攻击后仍可攻击 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);

		FCardDefinition Twice = Test::MakeCard(TEXT("Twice"), 3, 2, 4);
		Twice.AttacksPerTurn = 2;
		Test::PlaceCard(State, EFaction::Player, ELane::Middle, Twice);

		FCardInstance* Card = State.GetBoard().GetCard(EFaction::Player, ELane::Middle);
		if (TestNotNull(TEXT("两次攻击的牌在场上"), Card))
		{
			TestEqual(TEXT("每回合次数来自卡数据"), Card->AttacksPerTurn, 2);

			FAttackResolver::ResolveAttackPhase(State, EFaction::Player);
			TestEqual(TEXT("打了一次"), Card->AttacksUsedThisTurn, 1);
			TestTrue(TEXT("还有一次机会 → 仍算可攻击"), Card->CanAttackNow());
		}
	}

	// —— 3.5 「●」的语义：召唤失调 = 0 个；攻击后立刻减少；序列里带出这个值 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);

		// 召唤失调的两次攻击随从：一个 ● 都不该有
		FCardDefinition Twice = Test::MakeCard(TEXT("TwiceSick"), 3, 2, 4);
		Twice.AttacksPerTurn = 2;
		Test::PlaceCard(State, EFaction::Player, ELane::Left, Twice, nullptr, /*bReadyToAttack=*/false);
		{
			const FCardInstance* Sick = State.GetBoard().GetCard(EFaction::Player, ELane::Left);
			if (TestNotNull(TEXT("召唤失调的牌在场上"), Sick))
			{
				const int32 Dots = Sick->CanAttackNow() ? FMath::Max(0, Sick->AttacksPerTurn - Sick->AttacksUsedThisTurn) : 0;
				TestEqual(TEXT("召唤失调 → 0 个 ●"), Dots, 0);
			}
		}

		// 就绪的两次攻击随从：打一次后剩 1，攻击步骤里应带出这个数
		Test::PlaceCard(State, EFaction::Player, ELane::Right, Twice);
		const FAttackPhaseResult PhaseResult = FAttackResolver::ResolveAttackPhase(State, EFaction::Player);
		bool bFoundRight = false;
		for (const FAttackStep& Step : PhaseResult.Steps)
		{
			if (Step.Lane == ELane::Right)
			{
				bFoundRight = true;
				TestEqual(TEXT("攻击步骤带出「打完之后还剩 1 次」"), Step.AttackerAttacksRemainingAfter, 1);
			}
		}
		TestTrue(TEXT("右路的攻击被记录"), bFoundRight);
	}

	// —— 4. 新回合会重置已用次数 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);
		Test::PlaceCard(State, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("Reset"), 1, 2, 3));

		FCardInstance* Card = State.GetBoard().GetCard(EFaction::Player, ELane::Right);
		if (TestNotNull(TEXT("重置用例的牌在场上"), Card))
		{
			FAttackResolver::ResolveAttackPhase(State, EFaction::Player);
			TestEqual(TEXT("已用 1 次"), Card->AttacksUsedThisTurn, 1);

			FTurnEngine Engine(State, nullptr);
			Engine.EndTurn(EFaction::Player);
			Engine.EndTurn(EFaction::Opponent);

			// 玩家回合是在对手回合结束后才开始的，所以清零发生在第二次 EndTurn 之后
			TestEqual(TEXT("回到自己回合后已用次数清零"), Card->AttacksUsedThisTurn, 0);
			TestTrue(TEXT("新回合可以攻击"), Card->CanAttackNow());
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS