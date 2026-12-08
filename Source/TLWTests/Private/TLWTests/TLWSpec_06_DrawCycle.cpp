#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWFactionState.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 6：抽牌堆耗尽时弃牌堆洗回、牌组可无限循环；手牌上限 10 生效（第 3 节、第 11 节第 6 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_06_DrawCycle, "ThreeLaneWager.Day1.06_DrawCycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_06_DrawCycle::RunTest(const FString& Parameters)
{
	using namespace TLW;

	TArray<FCardDefinition> FiveCards;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		FiveCards.Add(Test::MakeCard(FName(*FString::Printf(TEXT("Card%d"), Index)), 1, 1, 1));
	}

	FDeck Deck;
	Deck.OwnerSide = EFaction::Player;
	Deck.Initialize(FiveCards, 1234);
	TestEqual(TEXT("抽牌堆 5 张"), Deck.NumDrawPile(), 5);
	TestEqual(TEXT("弃牌堆 0 张"), Deck.NumDiscardPile(), 0);

	TArray<FCardInstance> Drawn;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		FCardInstance Card;
		TestTrue(TEXT("抽牌堆未空时可抽"), Deck.DrawOne(Card));
		Drawn.Add(Card);
	}
	TestEqual(TEXT("抽牌堆已抽空"), Deck.NumDrawPile(), 0);

	for (const FCardInstance& Card : Drawn)
	{
		Deck.Discard(Card);
	}
	TestEqual(TEXT("弃回 5 张进弃牌堆"), Deck.NumDiscardPile(), 5);

	FCardInstance Reshuffled;
	TestTrue(TEXT("抽牌堆空时洗回弃牌堆后可继续抽"), Deck.DrawOne(Reshuffled));
	TestEqual(TEXT("洗回后弃牌堆清空"), Deck.NumDiscardPile(), 0);
	TestEqual(TEXT("洗回 5 张抽掉 1 张"), Deck.NumDrawPile(), 4);

	int32 SuccessfulDraws = 0;
	for (int32 Index = 0; Index < 30; ++Index)
	{
		FCardInstance Card;
		if (!Deck.DrawOne(Card))
		{
			break;
		}
		Deck.Discard(Card);
		++SuccessfulDraws;
	}
	TestEqual(TEXT("牌组可无限循环：连抽 30 次不断档"), SuccessfulDraws, 30);

	// 牌组比上限多 4 张：验证「进手到上限、溢出的进弃牌堆」
	const int32 OverflowCount = 4;
	const int32 DeckSize = Rules::HandLimit + OverflowCount;
	TArray<FCardDefinition> BigDeck;
	for (int32 Index = 0; Index < DeckSize; ++Index)
	{
		BigDeck.Add(Test::MakeCard(FName(*FString::Printf(TEXT("Big%d"), Index)), 1, 1, 1));
	}

	FFactionState Faction;
	Faction.Initialize(EFaction::Player, Rules::PlayerMaxEnergy, BigDeck, 77);
	const int32 DrawnIntoHand = Faction.DrawCards(DeckSize);
	TestEqual(TEXT("进手数等于手牌上限"), DrawnIntoHand, Rules::HandLimit);
	TestEqual(TEXT("手牌数 = 上限"), Faction.Hand.Num(), Rules::HandLimit);
	TestTrue(TEXT("手牌已满"), Faction.Hand.IsFull());
	TestEqual(TEXT("溢出的张数进弃牌堆"), Faction.Deck.NumDiscardPile(), OverflowCount);

	Faction.BeginTurn();
	TestEqual(TEXT("回合开始重置能量为上限"), Faction.GetEnergy(), Rules::PlayerMaxEnergy);
	TestEqual(TEXT("回合开始抽 1 张，但手牌已满 → 手牌不变"), Faction.Hand.Num(), Rules::HandLimit);

	FDeck SeededA;
	FDeck SeededB;
	SeededA.Initialize(FiveCards, 42);
	SeededB.Initialize(FiveCards, 42);
	bool bSameOrder = true;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		FCardInstance CardA;
		FCardInstance CardB;
		SeededA.DrawOne(CardA);
		SeededB.DrawOne(CardB);
		if (CardA.Definition.Id != CardB.Definition.Id)
		{
			bSameOrder = false;
		}
	}
	TestTrue(TEXT("同种子洗牌顺序一致"), bSameOrder);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
