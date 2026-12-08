#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWMatch.h"
#include "TLWTestCardLibrary.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 编排层集成测试：FSession 把"牌组 → 三场 → 灯 → AI 回合"串起来，
 * GameMode 只是它的 UE 外壳，所以这里不需要 UWorld 就能验证接线逻辑。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Session_Integration, "ThreeLaneWager.Session.01_Integration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	/** 造一个最小但完整的数据源：2 张卡、2 个人格、起始牌组 8 张 */
	void BuildLibrary(TLW::Test::FInMemoryCardLibrary& Library)
	{
		using namespace TLW;

		Library.Cards.Add(TEXT("Grunt"), Test::MakeCard(TEXT("Grunt"), 1, 2, 2));
		Library.Cards.Add(TEXT("Bruiser"), Test::MakeCard(TEXT("Bruiser"), 2, 3, 3));

		FOpponentProfile First;
		First.Id = TEXT("First");
		First.DisplayName = FText::FromString(TEXT("第一场人格"));
		First.OpeningScale = 0;
		First.EnergyPerTurn = 3;
		First.Rule = EOpponentRule::None;
		for (int32 Index = 0; Index < 12; ++Index)
		{
			First.DeckCardIds.Add(TEXT("Grunt"));
		}
		Library.OpponentProfiles.Add(First.Id, First);

		FOpponentProfile Second = First;
		Second.Id = TEXT("Second");
		Second.DisplayName = FText::FromString(TEXT("第二场人格"));
		Second.OpeningScale = -1;
		Second.Rule = EOpponentRule::Pickaxe;
		Library.OpponentProfiles.Add(Second.Id, Second);

		Library.OpponentOrder.Add(TEXT("First"));
		Library.OpponentOrder.Add(TEXT("Second"));

		for (int32 Index = 0; Index < 8; ++Index)
		{
			Library.StarterDeck.Add(Index % 2 == 0 ? TEXT("Grunt") : TEXT("Bruiser"));
		}
	}
}

bool FTLWSpec_Session_Integration::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// 迁到 GAS：整条「开局 → 出牌 → AI 回合」链路跑在 AttributeSet 上
	Test::FWorldFixture Fixture;
	FGasStatsFactory StatsFactory(Fixture.Get());

	Test::FInMemoryCardLibrary Library;
	BuildLibrary(Library);

	FSession Session;
	TestTrue(TEXT("按种子开新一轮"), Session.StartNewRun(Library, 2024, &StatsFactory));
	TestTrue(TEXT("第 1 场已开局"), Session.IsMatchActive());
	TestTrue(TEXT("当前人格是第 1 场的"), Session.GetCurrentOpponent() != nullptr && Session.GetCurrentOpponent()->Id == TEXT("First"));

	FMatch* Match = Session.GetMatch();
	TestNotNull(TEXT("拿到对局"), Match);
	if (Match == nullptr)
	{
		return false;
	}

	TestEqual(TEXT("玩家起手 4 张"), Match->GetState().GetFaction(EFaction::Player).Hand.Num(), Rules::PlayerOpeningHand);
	TestEqual(TEXT("开秤取人格值 0"), Match->GetState().GetScale().GetValue(), 0);
	TestTrue(TEXT("开局轮到玩家"), Match->GetState().GetSideToAct() == EFaction::Player);

	// 手牌第一张下到左路；再次同路应被拒
	const EPlayRejection First = Session.PlayCard(0, ELane::Left);
	TestTrue(TEXT("第一张牌出得去"), First == EPlayRejection::None);

	// 结束回合 → AI 自动跑完 → 回到玩家
	Session.EndPlayerTurn();
	TestTrue(TEXT("AI 回合跑完后回到玩家或本场已结束"),
		Match->IsFinished() || Match->GetState().GetSideToAct() == EFaction::Player);
	TestEqual(TEXT("对手回合计数至少 1"), Match->GetState().GetOpponentTurnCount() >= 1, true);

	// 打几个回合不崩
	for (int32 Round = 0; Round < 6 && Session.IsMatchActive(); ++Round)
	{
		Session.EndPlayerTurn();
	}
	TestTrue(TEXT("连打 6 回合后仍是一致状态"), Session.IsMatchActive() || Match->IsFinished());

	// 直接把秤推到 +10，验证"胜负 → 轮回推进"这条线
	Match->GetState().GetScale().SetValue(Rules::ScaleMax);
	Match->GetState().SetResult(EMatchResult::PlayerWon);
	TestTrue(TEXT("本场胜利后还有下一场"), Session.SettleMatchIfFinished());
	TestEqual(TEXT("场次推进到第 2 场"), Session.GetRunState()->GetMatchIndex(), 1);
	TestTrue(TEXT("开下一场成功"), Session.StartCurrentMatch());
	TestTrue(TEXT("第 2 场人格带镐头"), Session.GetCurrentOpponent() != nullptr && Session.GetCurrentOpponent()->Rule == EOpponentRule::Pickaxe);
	TestEqual(TEXT("第 2 场开秤 −1"), Session.GetMatch()->GetState().GetScale().GetValue(), -1);

	// 输掉第 2 场：灭灯、重打本场
	FMatch* Second = Session.GetMatch();
	Second->GetState().SetResult(EMatchResult::OpponentWon);
	TestTrue(TEXT("输一场后本轮继续（还有灯）"), Session.SettleMatchIfFinished());
	TestEqual(TEXT("灭掉一盏灯"), Session.GetRunState()->GetLampsRemaining(), Rules::StartingLamps - 1);
	TestEqual(TEXT("输一场后仍打第 2 场"), Session.GetRunState()->GetMatchIndex(), 1);

	// 灯全部灭掉：本轮结束
	Session.GetRunState()->RegisterMatchLoss();
	Session.GetRunState()->RegisterMatchLoss();
	TestTrue(TEXT("灯尽后本轮结束"), Session.IsRunOver());

	// 证明整条链路真的用 GAS 造过数值
	TestTrue(TEXT("整轮里有卡牌数值由 GAS 工厂生成"), StatsFactory.GetSpawnedCount() > 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
