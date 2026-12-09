#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWEffectResolver.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 复杂机制卡：效果全部来自表格配置（可多条、各带触发时机）。
 * 示例卡「指挥家」：入场推秤 -2；己方回合结束让己方所有随从获得冲锋。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_20_ComplexCardEffects, "ThreeLaneWager.Day4.20_ComplexCardEffects", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_20_ComplexCardEffects::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// —— 1. 入场推秤 -2：负值表示推向对面 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);

		FCardDefinition Conductor;
		Conductor.Id = TEXT("Conductor");
		Conductor.Type = ECardType::Minion;
		Conductor.Attack = 3;
		Conductor.Health = 4;

		FCardEffect PushBack;
		PushBack.Kind = EEffectKind::PushScale;
		PushBack.Magnitude = -2;
		PushBack.TargetKind = ETargetKind::None;
		PushBack.Trigger = ETriggerKind::None;
		Conductor.Effects.Add(PushBack);

		TestEqual(TEXT("开局秤为 0"), State.GetScale().GetValue(), 0);
		TestTrue(TEXT("入场效果解析成功"),
			FEffectResolver::ResolveCardEffect(State, EFaction::Player, Conductor, ELane::Left));
		TestEqual(TEXT("推秤 -2：秤变成 -2（推向对面）"), State.GetScale().GetValue(), -2);
	}

	// —— 2. 回合结束：己方所有随从获得冲锋 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);

		// 指挥家自己在左路（效果来源）
		Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Conductor"), 3, 3, 4));
		FCardInstance* Source = State.GetBoard().GetCard(EFaction::Player, ELane::Left);
		if (TestNotNull(TEXT("指挥家在场上"), Source))
		{
			FCardEffect GrantCharge;
			GrantCharge.Kind = EEffectKind::GrantCharge;
			GrantCharge.TargetKind = ETargetKind::AllFriendlyMinions;
			GrantCharge.Trigger = ETriggerKind::OwnerTurnEnd;
			Source->Definition.Effects.Add(GrantCharge);
		}

		// 中路放一张「召唤失调」的随从：回合结束后应获得冲锋
		Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Sick"), 2, 2, 2));
		FCardInstance* Ally = State.GetBoard().GetCard(EFaction::Player, ELane::Middle);
		if (TestNotNull(TEXT("被赋冲锋的随从在场上"), Ally))
		{
			Ally->bSummoningSick = true;

			// 中路放一个对位敌人：如果这次结束回合时盟友真的获得冲锋，它就应该当场打出去
			Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("Target"), 1, 1, 5));
			FCardInstance* Enemy = State.GetBoard().GetCard(EFaction::Opponent, ELane::Middle);
			const int32 EnemyHealthBefore = (Enemy != nullptr) ? Enemy->GetHealth() : 0;

			FTurnEngine Engine(State, nullptr);
			Engine.EndTurn(EFaction::Player);

			TestFalse(TEXT("回合结束效果：己方随从获得冲锋（可攻击）"), Ally->bSummoningSick);
			if (Enemy != nullptr)
			{
				TestTrue(TEXT("获得冲锋的随从当回合就打出去了"), Enemy->GetHealth() < EnemyHealthBefore);
			}
		}
	}

	// —— 3. 走真实出牌流程：随从的入场效果也要生效（以前只给法术结算） ——
	{
		FCombatState State;
		State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 4242);
		State.SetPhase(EMatchPhase::MainPhase);
		State.SetSideToAct(EFaction::Player);

		FCardDefinition Conductor;
		Conductor.Id = TEXT("Conductor");
		Conductor.Type = ECardType::Minion;
		Conductor.Cost = 0;
		Conductor.Attack = 3;
		Conductor.Health = 4;

		FCardEffect PushBack;
		PushBack.Kind = EEffectKind::PushScale;
		PushBack.Magnitude = -2;
		PushBack.TargetKind = ETargetKind::None;
		PushBack.Trigger = ETriggerKind::None;
		Conductor.Effects.Add(PushBack);

		FCardInstance Card;
		Card.ResetForPlay(Conductor, EFaction::Player, 1);
		State.GetFaction(EFaction::Player).Hand.AddCard(Card);

		FTurnEngine Engine(State, nullptr);
		FPlayRequest Request;
		Request.HandIndex = 0;
		Request.Lane = ELane::Middle;

		TestTrue(TEXT("随从能打出"), Engine.TryPlayCard(EFaction::Player, Request) == EPlayRejection::None);
		TestTrue(TEXT("随从落在中路"), State.GetBoard().GetCard(EFaction::Player, ELane::Middle) != nullptr);
		TestEqual(TEXT("入场推秤 -2 真的生效"), State.GetScale().GetValue(), -2);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS