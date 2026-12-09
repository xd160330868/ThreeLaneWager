#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRewardTypes.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWMatch.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 奖励组成来自对手数据：第一个对手只给一张卡，第二个给一张卡 + 一次删牌。
 * 这条用例验证「扩张奖励只需改数据」——代码里不该再有写死的 2 张卡 + 1 次删牌。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_18_RewardComposition, "ThreeLaneWager.Day4.18_RewardComposition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	TLW::Test::FInMemoryCardLibrary MakeCompositionLibrary()
	{
		TLW::Test::FInMemoryCardLibrary Library;

		const FName DeckCard(TEXT("CompDeck"));
		Library.Cards.Add(DeckCard, TLW::Test::MakeCard(DeckCard, 1, 1, 1));
		Library.StarterDeck.Add(DeckCard);

		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FName CardId(*FString::Printf(TEXT("CompReward%d"), Index));
			Library.Cards.Add(CardId, TLW::Test::MakeCard(CardId, 1, 2, 2));
			Library.RewardPool.Add(CardId);
		}

		// 奖励组成与 DT_Opponents 的现配置一致：前两场都是两张卡 + 一次删牌
		auto AddStandardRewards = [](TLW::FOpponentProfile& Profile)
		{
			TLW::FRewardGrant AddA;
			AddA.Kind = TLW::ERewardKind::AddCard;
			Profile.Rewards.Add(AddA);

			TLW::FRewardGrant AddB;
			AddB.Kind = TLW::ERewardKind::AddCard;
			Profile.Rewards.Add(AddB);

			TLW::FRewardGrant Remove;
			Remove.Kind = TLW::ERewardKind::RemoveCard;
			Profile.Rewards.Add(Remove);
		};

		// 第 1 个对手：两张卡 + 一次删牌
		TLW::FOpponentProfile First;
		First.Id = TEXT("FirstBoss");
		First.DisplayName = FText::FromString(TEXT("第一个对手"));
		AddStandardRewards(First);
		Library.OpponentProfiles.Add(First.Id, First);
		Library.OpponentOrder.Add(First.Id);

		// 第 2 个对手：同样是两张卡 + 一次删牌
		TLW::FOpponentProfile Second;
		Second.Id = TEXT("SecondBoss");
		Second.DisplayName = FText::FromString(TEXT("第二个对手"));
		AddStandardRewards(Second);
		Library.OpponentProfiles.Add(Second.Id, Second);
		Library.OpponentOrder.Add(Second.Id);

		// 第 3 个：不配奖励 → 走默认（两张卡 + 一次删牌）
		TLW::FOpponentProfile Third;
		Third.Id = TEXT("ThirdBoss");
		Third.DisplayName = FText::FromString(TEXT("第三个对手"));
		Library.OpponentProfiles.Add(Third.Id, Third);
		Library.OpponentOrder.Add(Third.Id);

		return Library;
	}

	void WinMatch(TLW::FSession& Session)
	{
		TLW::FCombatState& State = Session.GetMatch()->GetState();
		TLW::Test::PlaceCard(State, TLW::EFaction::Player, TLW::ELane::Left,
			TLW::Test::MakeCard(TEXT("BigHit"), 1, TLW::Rules::ScaleMax + 5, 5));
		State.SetPhase(TLW::EMatchPhase::MainPhase);
		State.SetSideToAct(TLW::EFaction::Player);
		Session.EndPlayerTurn();
		Session.SettleMatchIfFinished();
	}
}

bool FTLWSpec_18_RewardComposition::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library = MakeCompositionLibrary();

	FSession Session;
	if (!TestTrue(TEXT("开局成功"), Session.StartNewRun(Library, 2024)))
	{
		return false;
	}

	// —— 第 1 个对手：两张卡 + 一次删牌 ——
	WinMatch(Session);
	TestEqual(TEXT("第一个对手给 3 条奖励"), Session.GetPendingRewardCount(), 3);
	TestTrue(TEXT("第 1 条是加牌"), Session.GetPendingRewardKind(0) == ERewardKind::AddCard);
	TestTrue(TEXT("第 2 条是加牌"), Session.GetPendingRewardKind(1) == ERewardKind::AddCard);
	TestTrue(TEXT("第 3 条是删牌"), Session.GetPendingRewardKind(2) == ERewardKind::RemoveCard);
	TestEqual(TEXT("加牌奖励 2 次"), Session.GetAddRewardsRemaining(), 2);
	TestEqual(TEXT("删牌奖励 1 次"), Session.GetRemoveRewardsRemaining(), 1);

	TArray<FName> Offer;
	Session.GetAddRewardOffer(0, Offer);
	TestEqual(TEXT("这张卡奖励给三张备选"), Offer.Num(), FRunState::RewardChoiceCount);

	// 三张互不相同
	{
		TSet<FName> Unique;
		for (const FName& CardId : Offer)
		{
			Unique.Add(CardId);
		}
		TestEqual(TEXT("三张备选互不相同"), Unique.Num(), Offer.Num());
	}

	// 三条奖励里先领一条：剩下两条仍在（另一次加牌 + 一次删牌）
	TestTrue(TEXT("领到这张卡"), Session.TakeAddReward(0, 0));
	TestTrue(TEXT("还剩两条待领"), Session.HasPendingRewards());
	TestEqual(TEXT("剩下加牌 1 次"), Session.GetAddRewardsRemaining(), 1);
	TestEqual(TEXT("剩下删牌 1 次"), Session.GetRemoveRewardsRemaining(), 1);

	// 点继续 = 放弃剩下的，进入下一场
	Session.ClosePendingRewards();
	TestFalse(TEXT("继续后没有待领奖励"), Session.HasPendingRewards());
	TestTrue(TEXT("进入下一场"), Session.StartCurrentMatch());

	// —— 第 2 个对手：同样是两张卡 + 一次删牌 ——
	WinMatch(Session);
	TestEqual(TEXT("第二个对手也给 3 条奖励"), Session.GetPendingRewardCount(), 3);
	TestTrue(TEXT("第 1 条是加牌"), Session.GetPendingRewardKind(0) == ERewardKind::AddCard);
	TestTrue(TEXT("第 2 条是加牌"), Session.GetPendingRewardKind(1) == ERewardKind::AddCard);
	TestTrue(TEXT("第 3 条是删牌"), Session.GetPendingRewardKind(2) == ERewardKind::RemoveCard);
	TestEqual(TEXT("加牌奖励 2 次"), Session.GetAddRewardsRemaining(), 2);
	TestEqual(TEXT("删牌奖励 1 次"), Session.GetRemoveRewardsRemaining(), 1);

	// 存档往返：条目与已用状态都要一致
	FRunSaveData Save = Session.GetRunState()->ToSaveData();
	FSession Reloaded;
	if (TestTrue(TEXT("读档成功"), Reloaded.RestoreFromSaveData(Library, Save)))
	{
		TestEqual(TEXT("读档后条目数一致"), Reloaded.GetPendingRewardCount(), 3);
		TestTrue(TEXT("读档后第 3 条仍是删牌"), Reloaded.GetPendingRewardKind(2) == ERewardKind::RemoveCard);
		TestEqual(TEXT("读档后加牌次数一致"), Reloaded.GetAddRewardsRemaining(), 2);
	}

	// —— 点「继续」后：没领的奖励作废，存档不再停在「选奖励」阶段 ——
	{
		TLW::Test::FInMemoryCardLibrary CloseLibrary = MakeCompositionLibrary();
		TLW::FSession CloseSession;
		TestTrue(TEXT("新轮开局"), CloseSession.StartNewRun(CloseLibrary, 4242));

		TLW::FMatch* CloseMatch = CloseSession.GetMatch();
		if (TestNotNull(TEXT("有对局"), CloseMatch))
		{
			CloseMatch->GetState().SetResult(TLW::EMatchResult::PlayerWon);
			CloseSession.SettleMatchIfFinished();
			TestTrue(TEXT("胜利后有奖励待领"), CloseSession.HasPendingRewards());
			TestTrue(TEXT("阶段是选奖励"), CloseSession.GetBattlePhase() == TLW::EBattlePhase::ChoosingReward);

			CloseSession.ClosePendingRewards();
			TestFalse(TEXT("关闭后不再有待领奖励"), CloseSession.HasPendingRewards());
			TestTrue(TEXT("阶段回到战斗中"), CloseSession.GetBattlePhase() != TLW::EBattlePhase::ChoosingReward);
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
