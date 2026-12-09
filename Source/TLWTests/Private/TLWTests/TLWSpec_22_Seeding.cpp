#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWContent/TLWSession.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 随机种子：
 *   1. 同一轮种子下可复现（读档必须一样）
 *   2. 玩家与对手即使牌组完全相同，也不能洗出同一套顺序（以前两边共用一个种子）
 *   3. 一轮种子与当前时间相关，所以两次开局不一样
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_22_Seeding, "ThreeLaneWager.Day4.22_Seeding", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_22_Seeding::RunTest(const FString& Parameters)
{
	using namespace TLW;

	TArray<FCardDefinition> Deck;
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Deck.Add(Test::MakeCard(FName(*FString::Printf(TEXT("Card%02d"), Index)), 1, 1, 1));
	}

	// 抽牌堆顺序（前 N 张）：手牌就是从这里发的
	auto DrawOrder = [](FCombatState& State, EFaction Side, int32 Count)
	{
		TArray<FName> Order;
		FDeck& DeckRef = State.GetFaction(Side).Deck;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FCardInstance Card;
			if (DeckRef.DrawOne(Card))
			{
				Order.Add(Card.Definition.Id);
			}
		}
		return Order;
	};

	// —— 1. 同种子 → 完全相同的顺序（读档可复现） ——
	{
		FCombatState A;
		FCombatState B;
		A.InitializeMatch(0, Deck, Rules::PlayerMaxEnergy, Deck, 3, 5555);
		B.InitializeMatch(0, Deck, Rules::PlayerMaxEnergy, Deck, 3, 5555);

		const TArray<FName> OrderA = DrawOrder(A, EFaction::Player, 6);
		const TArray<FName> OrderB = DrawOrder(B, EFaction::Player, 6);
		TestEqual(TEXT("两边都抽到 6 张"), OrderA.Num(), 6);
		TestTrue(TEXT("同种子 → 抽牌顺序一致"), OrderA == OrderB);
	}

	// —— 2. 同一场里：双方牌组相同，洗出的顺序也必须不同 ——
	{
		FCombatState State;
		State.InitializeMatch(0, Deck, Rules::PlayerMaxEnergy, Deck, 3, 7777);

		const TArray<FName> PlayerOrder = DrawOrder(State, EFaction::Player, 6);
		const TArray<FName> OpponentOrder = DrawOrder(State, EFaction::Opponent, 6);

		TestEqual(TEXT("双方各抽到 6 张"), PlayerOrder.Num(), 6);
		TestTrue(TEXT("双方牌组相同也要洗出不同顺序（不是共用同一个种子）"), PlayerOrder != OpponentOrder);
	}

	// —— 3. 一轮种子与时间相关：连续取两次不会相同 ——
	{
		const int32 First = Rules::MakeTimeSeed();
		FPlatformProcess::Sleep(0.002f);
		const int32 Second = Rules::MakeTimeSeed();

		TestTrue(TEXT("种子非零"), First != 0 && Second != 0);
		TestTrue(TEXT("两次开局种子不同（与时间相关）"), First != Second);
	}

	// —— 4. 外部指定牌组（蓝图覆盖用）：原样开局，不再按卡表铺满 ——
	{
		TLW::Test::FInMemoryCardLibrary Library;
		const FName OnlyCard(TEXT("OnlyCard"));
		Library.Cards.Add(OnlyCard, Test::MakeCard(OnlyCard, 1, 1, 1));
		Library.StarterDeck.Add(OnlyCard);

		// 开局要有一个对手可用
		FOpponentProfile Boss;
		Boss.Id = TEXT("OverrideBoss");
		Boss.DisplayName = FText::FromString(TEXT("测试对手"));
		Boss.DeckCardIds.Add(OnlyCard);
		Boss.EnergyPerTurn = 3;
		Library.OpponentProfiles.Add(Boss.Id, Boss);
		Library.OpponentOrder.Add(Boss.Id);

		TArray<FName> OverrideDeck;
		OverrideDeck.Add(OnlyCard);
		OverrideDeck.Add(OnlyCard);

		FSession Session;
		TestTrue(TEXT("用指定牌组开局成功"), Session.StartNewRunWithDeck(Library, 999, OverrideDeck));

		const TArray<FName>* RunDeck = Session.GetRunDeck();
		if (TestNotNull(TEXT("拿得到牌组"), RunDeck))
		{
			TestEqual(TEXT("牌组就是给定那两张"), RunDeck->Num(), 2);
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS