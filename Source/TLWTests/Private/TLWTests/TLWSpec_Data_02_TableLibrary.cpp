#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Engine/DataTable.h"
#include "UObject/StrongObjectPtr.h"
#include "TLWData/TLWCardLibraryDataTable.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"
#include "TLWData/TLWRewardTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 数据驱动（第 13 节）：DataTable → FCardLibrary，规则层不需要知道资产存在。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data_TableLibrary, "ThreeLaneWager.Data.02_TableLibrary", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data_TableLibrary::RunTest(const FString& Parameters)
{
	using namespace TLW;

	TStrongObjectPtr<UDataTable> CardTable(NewObject<UDataTable>());
	CardTable->RowStruct = FTLWCardTableRow::StaticStruct();

	FTLWCardTableRow Grunt;
	Grunt.CardId = TEXT("Grunt");
	Grunt.Cost = 1;
	Grunt.Attack = 2;
	Grunt.Health = 3;
	CardTable->AddRow(TEXT("Grunt"), Grunt);

	FTLWCardTableRow Charger;
	Charger.CardId = TEXT("Charger");
	Charger.Cost = 2;
	Charger.Attack = 3;
	Charger.Health = 1;
	Charger.bCharge = true;
	CardTable->AddRow(TEXT("Charger"), Charger);

	TStrongObjectPtr<UDataTable> OpponentTable(NewObject<UDataTable>());
	OpponentTable->RowStruct = FTLWOpponentTableRow::StaticStruct();

	FTLWOpponentTableRow Butcher;
	Butcher.ProfileId = TEXT("Butcher");
	Butcher.OpeningScale = -1;
	Butcher.EnergyPerTurn = 4;
	Butcher.RuleId = TEXT("Pickaxe");
	OpponentTable->AddRow(TEXT("Butcher"), Butcher);

	TStrongObjectPtr<UDataTable> RewardTable(NewObject<UDataTable>());
	RewardTable->RowStruct = FTLWRewardTableRow::StaticStruct();
	FTLWRewardTableRow Reward1;
	Reward1.CardId = TEXT("Sword");
	RewardTable->AddRow(TEXT("Sword"), Reward1);
	FTLWRewardTableRow Reward2;
	Reward2.CardId = TEXT("Shield");
	RewardTable->AddRow(TEXT("Shield"), Reward2);

	TArray<FName> Order;
	Order.Add(TEXT("Butcher"));

	FCardLibraryDataTable Library;
	Library.Initialize(CardTable.Get(), OpponentTable.Get(), RewardTable.Get(), Order);

	TestEqual(TEXT("卡表 2 行"), Library.NumCards(), 2);
	TestEqual(TEXT("人格表 1 行"), Library.NumOpponents(), 1);

	const FCardDefinition* Found = Library.FindCard(TEXT("Charger"));
	TestTrue(TEXT("按 ID 查到冲锋牌"), Found != nullptr);
	if (Found != nullptr)
	{
		TestEqual(TEXT("费用来自数据行"), Found->Cost, 2);
		TestTrue(TEXT("冲锋标志来自数据行"), Found->bCharge);
	}
	TestTrue(TEXT("查不到就是空指针"), Library.FindCard(TEXT("Missing")) == nullptr);

	FOpponentProfile Profile;
	TestTrue(TEXT("查到人格"), Library.FindOpponentProfile(TEXT("Butcher"), Profile));
	TestEqual(TEXT("开秤偏移来自数据行"), Profile.OpeningScale, -1);
	TestTrue(TEXT("规则来自数据行"), Profile.Rule == EOpponentRule::Pickaxe);
	TestFalse(TEXT("查不到人格返回 false"), Library.FindOpponentProfile(TEXT("Nobody"), Profile));

	TArray<FName> Pool;
	Library.GetRewardPool(Pool);
	TestEqual(TEXT("奖励池 2 张"), Pool.Num(), 2);

	TArray<FName> GotOrder;
	Library.GetOpponentOrder(GotOrder);
	TestEqual(TEXT("人格顺序透传"), GotOrder.Num(), 1);
	TestTrue(TEXT("顺序内容一致"), GotOrder.Num() == 1 && GotOrder[0] == TEXT("Butcher"));

	FCardLibraryDataTable Empty;
	Empty.Initialize(nullptr, nullptr, nullptr, TArray<FName>());
	TestEqual(TEXT("空表不崩：0 张卡"), Empty.NumCards(), 0);
	TestTrue(TEXT("空表查卡返回空"), Empty.FindCard(TEXT("Grunt")) == nullptr);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
