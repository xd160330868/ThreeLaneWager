#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Engine/DataTable.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWData/TLWAssetFinder.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/** 资产里「铁壁」这一行到底配成了什么（指向性法术能不能选己方随从的关键数据） */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data04_SpellScope, "ThreeLaneWager.Data.04_SpellScope", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data04_SpellScope::RunTest(const FString& Parameters)
{
	UDataTable* Cards = TLW::FindAssetByNameAs<UDataTable>(TEXT("DT_Cards"));
	if (!TestNotNull(TEXT("DT_Cards 存在"), Cards))
	{
		return false;
	}

	const FTLWCardTableRow* Row = Cards->FindRow<FTLWCardTableRow>(TEXT("IronWall"), TEXT("SpellScope"), false);
	if (!TestNotNull(TEXT("有 IronWall（铁壁）这一行"), Row))
	{
		return false;
	}

	TestTrue(TEXT("铁壁是法术"), Row->Category == ETLWCardCategory::Spell);
	if (TestEqual(TEXT("铁壁带一条效果"), Row->Effects.Num(), 1))
	{
		AddInfo(FString::Printf(TEXT("铁壁：Category=%d EffectKind=%d Scope=%d Magnitude=%d Cost=%d"),
			static_cast<int32>(Row->Category), static_cast<int32>(Row->Effects[0].Kind),
			static_cast<int32>(Row->Effects[0].TargetScope), Row->Effects[0].Magnitude, Row->Cost));
		TestTrue(TEXT("铁壁的效果是给护盾"), Row->Effects[0].Kind == ETLWCardEffectKind::GrantShield);
		TestTrue(TEXT("铁壁的目标范围是「选己方随从」"), Row->Effects[0].TargetScope == ETLWEffectTargetScope::ChosenFriendlyMinion);
		TestEqual(TEXT("铁壁的护盾量 3"), Row->Effects[0].Magnitude, 3);
	}
	TestEqual(TEXT("铁壁费用 1"), Row->Cost, 1);

	// 规则层：指向己方随从的法术应能打出并加上护盾（不依赖界面）
	TLW::FCardDefinition Spell = Row->ToCardDefinition();
	TestTrue(TEXT("转换后 TargetKind = FriendlyMinion"), Spell.GetRequiredTargetKind() == TLW::ETargetKind::FriendlyMinion);

	TLW::FCombatState State;
	State.InitializeMatch(0, TArray<TLW::FCardDefinition>(), TLW::Rules::PlayerMaxEnergy, TArray<TLW::FCardDefinition>(), 3, 5);
	TLW::Test::PlaceCard(State, TLW::EFaction::Player, TLW::ELane::Middle, TLW::Test::MakeCard(TEXT("铁匠靶子"), 1, 2, 3));

	TLW::FCardInstance SpellCard;
	SpellCard.ResetForPlay(Spell, TLW::EFaction::Player, 900);
	State.GetFaction(TLW::EFaction::Player).Hand.AddCard(SpellCard);

	const int32 ShieldBefore = State.GetBoard().GetCard(TLW::EFaction::Player, TLW::ELane::Middle)->GetShield();
	// 出牌要求主阶段 + 该方行动 + 有能量（初始局面能量是 0）
	State.SetPhase(TLW::EMatchPhase::MainPhase);
	State.SetSideToAct(TLW::EFaction::Player);
	State.GetFaction(TLW::EFaction::Player).SetEnergy(TLW::Rules::PlayerMaxEnergy);

	TLW::FTurnEngine Engine(State, nullptr);
	const TLW::EPlayRejection Result = Engine.TryPlayCard(TLW::EFaction::Player, TLW::FPlayRequest(0, TLW::ELane::Middle));
	TestTrue(FString::Printf(TEXT("指向己方随从的护盾法术可以打出（拒绝码=%d）"), static_cast<int32>(Result)), Result == TLW::EPlayRejection::None);
	if (Result == TLW::EPlayRejection::None)
	{
		TestEqual(TEXT("护盾 +3（可叠加）"), State.GetBoard().GetCard(TLW::EFaction::Player, TLW::ELane::Middle)->GetShield(), ShieldBefore + 3);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS