#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWMatch.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 战后奖励：2 次三选一加牌 + 1 次删牌。
 * 关键约束：每次奖励只能用一次、加牌受牌组上限限制、删牌真的从牌组里消失、进度要能存档。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_17_Rewards, "ThreeLaneWager.Day4.17_Rewards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	TLW::Test::FInMemoryCardLibrary MakeRewardLibrary()
	{
		TLW::Test::FInMemoryCardLibrary Library;

		// 牌组里有一张用来删
		const FName DeckCard(TEXT("DeckCard"));
		Library.Cards.Add(DeckCard, TLW::Test::MakeCard(DeckCard, 1, 1, 1));
		Library.StarterDeck.Add(DeckCard);

		// 奖励池 6 张
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FName CardId(*FString::Printf(TEXT("Reward%d"), Index));
			Library.Cards.Add(CardId, TLW::Test::MakeCard(CardId, 1, 2, 2));
			Library.RewardPool.Add(CardId);
		}

		// 三个对手：赢下第 1 场后要能开第 2 场
		for (int32 Index = 0; Index < TLW::Rules::TotalMatches; ++Index)
		{
			const FName ProfileId(*FString::Printf(TEXT("RewardOpponent%d"), Index));
			TLW::FOpponentProfile Profile;
			Profile.Id = ProfileId;
			Profile.DisplayName = FText::FromString(TEXT("奖励测试对手"));
			Library.OpponentProfiles.Add(ProfileId, Profile);
			Library.OpponentOrder.Add(ProfileId);
		}
		return Library;
	}

	/** 把秤推到端值直接赢下本场 */
	void WinCurrentMatch(TLW::FSession& Session)
	{
		TLW::FCombatState& State = Session.GetMatch()->GetState();
		TLW::Test::PlaceCard(State, TLW::EFaction::Player, TLW::ELane::Left,
			TLW::Test::MakeCard(TEXT("BigAttacker"), 1, TLW::Rules::ScaleMax + 5, 5));
		State.SetPhase(TLW::EMatchPhase::MainPhase);
		State.SetSideToAct(TLW::EFaction::Player);
		Session.EndPlayerTurn();
		Session.SettleMatchIfFinished();
	}
}

bool FTLWSpec_17_Rewards::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library = MakeRewardLibrary();

	FSession Session;
	if (!TestTrue(TEXT("开局成功"), Session.StartNewRun(Library, 9001)))
	{
		return false;
	}

	TestFalse(TEXT("开局时没有待领奖励"), Session.HasPendingRewards());

	WinCurrentMatch(Session);

	TestTrue(TEXT("胜利后有奖励待领"), Session.HasPendingRewards());
	TestEqual(TEXT("两次三选一加牌"), Session.GetAddRewardsRemaining(), FRunState::DefaultAddRewardCount());
	TestEqual(TEXT("一次删牌"), Session.GetRemoveRewardsRemaining(), 1);

	TArray<FName> Offer0;
	TArray<FName> Offer1;
	Session.GetAddRewardOffer(0, Offer0);
	Session.GetAddRewardOffer(1, Offer1);
	TestEqual(TEXT("第一次奖励有三张"), Offer0.Num(), FRunState::RewardChoiceCount);
	TestEqual(TEXT("第二次奖励有三张"), Offer1.Num(), FRunState::RewardChoiceCount);
	// 每一次三选一独立抽取：组内三张必须不同（两次之间可以重复）
	auto AllDistinct = [](const TArray<FName>& Cards)
	{
		TSet<FName> Unique;
		for (const FName& Card : Cards)
		{
			Unique.Add(Card);
		}
		return Unique.Num() == Cards.Num();
	};
	TestTrue(TEXT("第一组三张互不相同"), AllDistinct(Offer0));
	TestTrue(TEXT("第二组三张互不相同"), AllDistinct(Offer1));

	const int32 DeckBefore = Session.GetRunDeck()->Num();

	// 选第一组的第 0 张
	TestTrue(TEXT("领到第一张加牌奖励"), Session.TakeAddReward(0, 0));
	TestEqual(TEXT("牌组 +1"), Session.GetRunDeck()->Num(), DeckBefore + 1);
	TestEqual(TEXT("剩余加牌奖励 -1"), Session.GetAddRewardsRemaining(), 1);
	TestTrue(TEXT("这一组已用掉"), Session.IsAddRewardUsed(0));
	TestFalse(TEXT("同一组不能领第二次"), Session.TakeAddReward(0, 1));
	TestFalse(TEXT("剩余加牌奖励不变"), Session.GetAddRewardsRemaining() != 1);

	// 第二次加牌奖励
	TestTrue(TEXT("领到第二张加牌奖励"), Session.TakeAddReward(1, 2));
	TestEqual(TEXT("牌组再 +1"), Session.GetRunDeck()->Num(), DeckBefore + 2);
	TestEqual(TEXT("加牌奖励用尽"), Session.GetAddRewardsRemaining(), 0);

	// 删牌
	const int32 DeckBeforeRemove = Session.GetRunDeck()->Num();
	TestTrue(TEXT("删掉牌组第一张"), Session.TakeRemoveReward(0));
	TestEqual(TEXT("牌组 -1"), Session.GetRunDeck()->Num(), DeckBeforeRemove - 1);
	TestEqual(TEXT("删牌奖励用尽"), Session.GetRemoveRewardsRemaining(), 0);
	TestFalse(TEXT("奖励已领完"), Session.HasPendingRewards());

	// 存档 → 读档：奖励进度与牌组必须一���
	FRunSaveData Save = Session.GetRunState()->ToSaveData();
	FSession Loaded;
	if (TestTrue(TEXT("读档成功"), Loaded.RestoreFromSaveData(Library, Save)))
	{
		TestEqual(TEXT("读档后牌组张数一致"), Loaded.GetRunDeck()->Num(), Session.GetRunDeck()->Num());
		TestEqual(TEXT("读档后没有待领奖励"), Loaded.HasPendingRewards(), false);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
