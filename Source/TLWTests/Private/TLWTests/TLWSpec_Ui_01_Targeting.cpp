#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWGame/TLWUiTargeting.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/** 界面还没有拖拽/点选时的手牌落点选择：必须挑到能出牌的那条路。 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Ui01_Targeting, "ThreeLaneWager.UI.01_HandTargeting", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Ui01_Targeting::RunTest(const FString& Parameters)
{
	using namespace TLW;

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 11);

	// 空场：随从落左路
	FCardInstance Minion;
	Minion.ResetForPlay(Test::MakeCard(TEXT("小兵"), 1, 1, 2), EFaction::Player, 1);
	TestEqual(TEXT("空场随从落左路"), TLW::UI::PickLaneForCard(State, EFaction::Player, Minion), 0);

	// 左路占住后落中路
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("占位"), 1, 1, 3));
	TestEqual(TEXT("左路占住后落中路"), TLW::UI::PickLaneForCard(State, EFaction::Player, Minion), 1);

	// 三路全满：随从没有落点
	Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("占位2"), 1, 1, 3));
	Test::PlaceCard(State, EFaction::Player, ELane::Right, Test::MakeCard(TEXT("占位3"), 1, 1, 3));
	TestEqual(TEXT("三路全满随从无处可下"), TLW::UI::PickLaneForCard(State, EFaction::Player, Minion), static_cast<int32>(INDEX_NONE));

	// 指向敌方随从的法术：挑敌方有牌的路（敌方中路有牌）
	Test::PlaceCard(State, EFaction::Opponent, ELane::Middle, Test::MakeCard(TEXT("敌兵"), 1, 1, 4));
	FCardDefinition DamageDefinition = Test::MakeCard(TEXT("陷阱"), 1, 1, 0);
	DamageDefinition.Type = ECardType::Spell;
	{
		FCardEffect Damage;
		Damage.Kind = EEffectKind::DamageEnemyMinion;
		Damage.Magnitude = 3;
		Damage.TargetKind = ETargetKind::EnemyMinion;
		DamageDefinition.Effects.Add(Damage);
	}
	FCardInstance DamageSpell;
	DamageSpell.ResetForPlay(DamageDefinition, EFaction::Player, 2);
	TestEqual(TEXT("指向敌方法术挑敌方有牌的中路"), TLW::UI::PickLaneForCard(State, EFaction::Player, DamageSpell), 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
