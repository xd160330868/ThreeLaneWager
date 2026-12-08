#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWMatch.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 每一次攻击都要留下「受击方打完之后」的血/盾：
 * 界面据此在攻击动画结束时立刻更新（击杀→当场消失，未击杀→当场掉血），
 * 否则对手随后在同位置再召唤同名随从时，玩家会以为场上什么都没变。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_16_VictimStatePerStep, "ThreeLaneWager.Day4.16_VictimStatePerStep", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_16_VictimStatePerStep::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library;
	const FName DeckCard(TEXT("VictimDeck"));
	Library.Cards.Add(DeckCard, Test::MakeCard(DeckCard, 1, 1, 1));
	Library.StarterDeck.Add(DeckCard);
	const FName ProfileId(TEXT("VictimOpponent"));
	FOpponentProfile Profile;
	Profile.Id = ProfileId;
	Profile.DisplayName = FText::FromString(TEXT("受击测试对手"));
	Library.OpponentProfiles.Add(ProfileId, Profile);
	Library.OpponentOrder.Add(ProfileId);

	FSession Session;
	if (!TestTrue(TEXT("开局成功"), Session.StartNewRun(Library, 4242)))
	{
		return false;
	}

	FCombatState& State = Session.GetMatch()->GetState();
	// 左路：5 攻打 2 血 → 击杀；中路：3 攻打 5 血 → 剩 2
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Killer"), 1, 5, 4));
	Test::PlaceCard(State, EFaction::Opponent, ELane::Left, Test::MakeCard(TEXT("Fragile"), 1, 1, 2));
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("Hitter"), 1, 3, 4));
	Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("Tank"), 1, 1, 5));
	State.SetPhase(EMatchPhase::MainPhase);
	State.SetSideToAct(EFaction::Player);

	const FTLWTurnSequence Sequence = Session.EndPlayerTurn();

	const FAttackStep* KillStep = nullptr;
	const FAttackStep* HurtStep = nullptr;
	for (const FAttackStep& Step : Sequence.PlayerAttack.Steps)
	{
		if (Step.Lane == ELane::Left) { KillStep = &Step; }
		if (Step.Lane == ELane::Middle) { HurtStep = &Step; }
	}

	if (TestNotNull(TEXT("左路有攻击记录"), KillStep))
	{
		TestTrue(TEXT("左路击杀"), KillStep->bVictimDied);
		TestEqual(TEXT("左路受击后生命为 0"), KillStep->VictimHealthAfter, 0);
	}

	// —— 阵亡的随从必须进它自己那方的弃牌堆 ——
	// 注意：整回合跑完会重新洗牌（弃牌堆会洗回抽牌堆），所以这里单独跑一次攻击阶段再断言
	FSession Fresh;
	if (!TestTrue(TEXT("新会话开局"), Fresh.StartNewRun(Library, 5555)))
	{
		return false;
	}

	FCombatState& FreshState = Fresh.GetMatch()->GetState();
	Test::PlaceCard(FreshState, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Killer2"), 1, 5, 4));
	Test::PlaceCard(FreshState, EFaction::Opponent, ELane::Left, Test::MakeCard(TEXT("Fragile2"), 1, 1, 2));

	const FAttackPhaseResult AttackResult = FAttackResolver::ResolveAttackPhase(FreshState, EFaction::Player);
	TestEqual(TEXT("攻击阶段击杀了一步"), AttackResult.Steps.Num(), 1);
	TestEqual(TEXT("敌方弃牌堆里有被击杀的随从"), FreshState.GetFaction(EFaction::Opponent).Deck.NumDiscardPile(), 1);
	TestTrue(TEXT("敌方场上左路已空"), FreshState.GetBoard().GetCard(EFaction::Opponent, ELane::Left) == nullptr);

	if (TestNotNull(TEXT("中路有攻击记录"), HurtStep))
	{
		TestFalse(TEXT("中路未击杀"), HurtStep->bVictimDied);
		TestEqual(TEXT("中路受击后生命剩 2"), HurtStep->VictimHealthAfter, 2);
		TestEqual(TEXT("中路受击后护盾为 0"), HurtStep->VictimShieldAfter, 0);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
