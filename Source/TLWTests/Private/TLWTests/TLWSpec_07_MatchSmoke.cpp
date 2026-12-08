#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCardLibrary.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWMatch.h"
#include "TLWRules/TLWOpponentRuleHooks.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 收口冒烟：用真实 FMatch 跑一场——建局（开秤/能量/起手）、出牌、交回合，
 * 验证 TLWCore 与 TLWRules 拼起来能自己转（不含人格规则，钩子传 nullptr）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_07_MatchSmoke, "ThreeLaneWager.Day1.07_MatchSmoke", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_07_MatchSmoke::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library;
	Library.Cards.Add(TEXT("Grunt"), Test::MakeCard(TEXT("Grunt"), 1, 1, 2));
	Library.Cards.Add(TEXT("Bruiser"), Test::MakeCard(TEXT("Bruiser"), 3, 2, 4));

	TArray<FName> Deck;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Deck.Add(TEXT("Grunt"));
		Deck.Add(TEXT("Bruiser"));
	}
	TestEqual(TEXT("测试牌组 12 张"), Deck.Num(), Rules::StarterDeckSize);

	FOpponentProfile Profile;
	Profile.Id = TEXT("TestOpponent");
	Profile.DisplayName = FText::FromString(TEXT("测试人格"));
	Profile.OpeningScale = -1;
	Profile.EnergyPerTurn = 3;
	Profile.DeckCardIds = Deck;

	FMatch Match;
	TestTrue(TEXT("建立对局成功"), Match.Setup(Profile, Library, Deck, 1234, TUniquePtr<IOpponentRuleHook>()));

	FCombatState& State = Match.GetState();
	TestEqual(TEXT("开秤偏移取人格值 −1"), State.GetScale().GetValue(), -1);
	TestEqual(TEXT("玩家起手 4 张"), State.GetFaction(EFaction::Player).Hand.Num(), Rules::PlayerOpeningHand);
	TestEqual(TEXT("对手起手 3 张"), State.GetFaction(EFaction::Opponent).Hand.Num(), Rules::OpponentOpeningHand);
	TestEqual(TEXT("玩家能量 4"), State.GetFaction(EFaction::Player).GetEnergy(), Rules::PlayerMaxEnergy);
	TestTrue(TEXT("开局由玩家行动"), State.GetSideToAct() == EFaction::Player);
	TestTrue(TEXT("开局即主阶段"), State.GetPhase() == EMatchPhase::MainPhase);

	TestTrue(TEXT("玩家能出第一张牌"), Match.GetTurnEngine().TryPlayCard(EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::None);
	TestTrue(TEXT("出牌后左路有牌"), State.GetBoard().GetCard(EFaction::Player, ELane::Left) != nullptr);

	for (int32 Round = 0; Round < 8 && !Match.IsFinished(); ++Round)
	{
		const EFaction Acting = State.GetSideToAct();
		Match.GetTurnEngine().EndTurn(Acting);
	}

	TestTrue(TEXT("打到 8 个回合后仍在，或已分出胜负（不崩不自锁）"),
		Match.IsFinished() || State.GetSideToAct() == EFaction::Player);
	TestTrue(TEXT("回合计时一直在推进"), State.GetTurnNumber() >= 1);
	TestTrue(TEXT("对手回合计数一直在推进"), State.GetOpponentTurnCount() >= 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
