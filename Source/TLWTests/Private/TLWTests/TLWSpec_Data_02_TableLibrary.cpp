#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "UObject/StrongObjectPtr.h"
#include "TLWData/TLWCardLibraryDataTable.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/** 数据驱动（第 13 节）：DataTable → FCardLibrary，规则层不需要知道资产存在。 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data_TableLibrary, "ThreeLaneWager.Data.02_TableLibrary", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data_TableLibrary::RunTest(const FString& Parameters)
{
	using namespace TLW;

	const FGameplayTag ChargeTag = FGameplayTag::RequestGameplayTag(TEXT("Card.Keyword.Charge"), false);

	TStrongObjectPtr<UDataTable> CardTable(NewObject<UDataTable>());
	CardTable->RowStruct = FTLWCardTableRow::StaticStruct();

	FTLWCardTableRow Grunt;
	Grunt.CardId = TEXT("Grunt");
	Grunt.Category = ETLWCardCategory::Minion;
	Grunt.Cost = 1;
	Grunt.Minion.Attack = 2;
	Grunt.Minion.Health = 3;
	Grunt.bInReward = false;   // 初始牌不进奖励池
	CardTable->AddRow(TEXT("Grunt"), Grunt);

	FTLWCardTableRow Charger;
	Charger.CardId = TEXT("Charger");
	Charger.Category = ETLWCardCategory::Minion;
	Charger.Cost = 2;
	Charger.Minion.Attack = 3;
	Charger.Minion.Health = 1;
	{
		FTLWCardEffect Charge;
		Charge.Kind = ETLWCardEffectKind::GrantCharge;
		Charge.TargetScope = ETLWEffectTargetScope::SelfLane;
		Charger.Effects.Add(Charge);
	}
	CardTable->AddRow(TEXT("Charger"), Charger);

	FTLWCardTableRow Bolt;
	Bolt.CardId = TEXT("Bolt");
	Bolt.Category = ETLWCardCategory::Spell;
	Bolt.Cost = 2;
	{
		FTLWCardEffect Damage;
		Damage.Kind = ETLWCardEffectKind::DamageEnemyMinion;
		Damage.Magnitude = 3;
		Damage.TargetScope = ETLWEffectTargetScope::ChosenEnemyMinion;
		Bolt.Effects.Add(Damage);
	}
	CardTable->AddRow(TEXT("Bolt"), Bolt);

	TStrongObjectPtr<UDataTable> OpponentTable(NewObject<UDataTable>());
	OpponentTable->RowStruct = FTLWOpponentTableRow::StaticStruct();
	FTLWOpponentTableRow Butcher;
	Butcher.MatchOrder = 2;
	Butcher.ProfileId = TEXT("Butcher");
	Butcher.OpeningScale = -1;
	Butcher.EnergyPerTurn = 4;
	Butcher.RuleId = TEXT("Pickaxe");
	OpponentTable->AddRow(TEXT("Butcher"), Butcher);

	FCardLibraryDataTable Library;
	Library.Initialize(CardTable.Get(), OpponentTable.Get(), TArray<FName>());
	TestEqual(TEXT("卡表 3 行"), Library.NumCards(), 3);
	TestEqual(TEXT("人格表 1 行"), Library.NumOpponents(), 1);

	const FCardDefinition* ChargerCard = Library.FindCard(TEXT("Charger"));
	if (TestNotNull(TEXT("查到 Charger"), ChargerCard))
	{
		TestEqual(TEXT("费用来自数据行"), ChargerCard->Cost, 2);
		TestTrue(TEXT("冲锋来自 GrantCharge 效果"), ChargerCard->HasEffect(EEffectKind::GrantCharge));
	}

	const FCardDefinition* BoltCard = Library.FindCard(TEXT("Bolt"));
	if (TestNotNull(TEXT("查到 Bolt"), BoltCard))
	{
		TestTrue(TEXT("法术类型"), BoltCard->Type == ECardType::Spell);
		TestTrue(TEXT("效果映射"), BoltCard->HasEffect(EEffectKind::DamageEnemyMinion));
	}
	TestTrue(TEXT("查不到就是空指针"), Library.FindCard(TEXT("Missing")) == nullptr);

	// 开局牌组改由 DA_StarterDeck / 蓝图提供，数据表实现返回空
	TArray<FName> Starter;
	Library.GetStarterDeck(Starter);
	TestEqual(TEXT("数据表不再决定开局牌组"), Starter.Num(), 0);

	// 奖励池 = 勾了 bInReward 的行：Grunt 没勾，Charger / Bolt 勾了（默认 true）
	TArray<FName> RewardPool;
	Library.GetRewardPool(RewardPool);
	TestFalse(TEXT("Grunt 不在奖励池"), RewardPool.Contains(FName(TEXT("Grunt"))));
	TestTrue(TEXT("Charger 在奖励池"), RewardPool.Contains(FName(TEXT("Charger"))));

	FOpponentProfile Profile;
	TestTrue(TEXT("查到人格"), Library.FindOpponentProfile(TEXT("Butcher"), Profile));
	TestTrue(TEXT("规则来自数据行"), Profile.Rule == EOpponentRule::Pickaxe);

	TArray<FName> Order;
	Library.GetOpponentOrder(Order);
	TestEqual(TEXT("没给顺序时按 MatchOrder 推出 1 场"), Order.Num(), 1);

	TArray<FName> Pool;
	Library.GetRewardPool(Pool);
	TestEqual(TEXT("奖励池 = 勾了 bInReward 的 2 张"), Pool.Num(), 2);
	TestTrue(TEXT("Bolt 在奖励池里"), Pool.Contains(FName(TEXT("Bolt"))));

	FCardLibraryDataTable Empty;
	Empty.Initialize(nullptr, nullptr, TArray<FName>());
	TestEqual(TEXT("空表不崩：0 张卡"), Empty.NumCards(), 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
