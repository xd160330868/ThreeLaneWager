#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWRules/TLWMatch.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 读档后必须是「同一副牌、同一顺序」：靠存档里的 BattleSeed 重开战斗。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_14_SaveLoadDeterminism, "ThreeLaneWager.Day4.14_SaveLoadDeterminism", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	TLW::Test::FInMemoryCardLibrary MakeSaveLibrary()
	{
		TLW::Test::FInMemoryCardLibrary Library;
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const FName CardId(*FString::Printf(TEXT("SaveCard%d"), Index));
			const TLW::FCardDefinition Definition = TLW::Test::MakeCard(CardId, 1, 2, 3);
			Library.Cards.Add(CardId, Definition);
			Library.StarterDeck.Add(CardId);
		}

		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FName ProfileId(*FString::Printf(TEXT("SaveOpponent%d"), Index));
			TLW::FOpponentProfile Profile;
			Profile.Id = ProfileId;
			Profile.DisplayName = FText::FromString(TEXT("存档测试对手"));
			Profile.EnergyPerTurn = 3;
			Library.OpponentProfiles.Add(ProfileId, Profile);
			Library.OpponentOrder.Add(ProfileId);
		}
		return Library;
	}

	TArray<FName> HandIds(TLW::FSession& Session)
	{
		TArray<FName> Ids;
		TLW::FMatch* Match = Session.GetMatch();
		if (Match == nullptr)
		{
			return Ids;
		}
		for (const TLW::FCardInstance& Card : Match->GetState().GetFaction(TLW::EFaction::Player).Hand.GetCards())
		{
			Ids.Add(Card.Definition.Id);
		}
		return Ids;
	}
}

bool FTLWSpec_14_SaveLoadDeterminism::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library = MakeSaveLibrary();

	FSession Original;
	if (!TestTrue(TEXT("开局成功"), Original.StartNewRun(Library, 20241208)))
	{
		return false;
	}

	const TArray<FName> HandBefore = HandIds(Original);
	TestTrue(TEXT("开局有手牌"), HandBefore.Num() > 0);

	FRunSaveData Save = Original.GetRunState()->ToSaveData();
	Save.BattleSeed = Original.GetMatchSeed();
	Save.BattlePhase = Original.GetBattlePhase();
	Save.OpponentId = Original.GetCurrentOpponent()->Id;

	TestEqual(TEXT("战斗中阶段"), static_cast<int32>(Save.BattlePhase), static_cast<int32>(EBattlePhase::InBattle));
	TestTrue(TEXT("BattleSeed 非 0"), Save.BattleSeed != 0);

	FSession Loaded;
	if (!TestTrue(TEXT("读档成功"), Loaded.RestoreFromSaveData(Library, Save)))
	{
		return false;
	}

	TestEqual(TEXT("场次一致"), Loaded.GetRunState()->GetMatchIndex(), Save.MatchIndex);
	TestEqual(TEXT("剩余灯一致"), Loaded.GetRunState()->GetLampsRemaining(), Save.LampsRemaining);
	TestEqual(TEXT("本场种子一致"), Loaded.GetMatchSeed(), Save.BattleSeed);
	TestTrue(TEXT("对手一致"), Loaded.GetCurrentOpponent() != nullptr && Loaded.GetCurrentOpponent()->Id == Save.OpponentId);

	const TArray<FName> HandAfter = HandIds(Loaded);
	TestEqual(TEXT("手牌张数一致"), HandAfter.Num(), HandBefore.Num());
	bool bSameOrder = HandAfter.Num() == HandBefore.Num();
	for (int32 Index = 0; Index < HandBefore.Num() && bSameOrder; ++Index)
	{
		bSameOrder = HandAfter[Index] == HandBefore[Index];
	}
	TestTrue(TEXT("手牌内容与顺序一致（种子控制抽牌堆）"), bSameOrder);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
