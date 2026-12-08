#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Engine/DataTable.h"
#include "HAL/FileManager.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"
#include "TLWData/TLWRewardTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 生成三张数据表资产（第 5.2/5.3/6 节）：DT_Cards 27 行、DT_Opponents 3 行、DT_Rewards 6 行。
 * 内容以本文件的种子表为准，跑一次即可产出可提交的 .uasset；重复跑会覆盖重建。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWEditorSeedTables, "ThreeLaneWager.Editor.01_SeedTables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	struct FCardSeed
	{
		const TCHAR* Id;
		const TCHAR* DisplayName;
		int32 Cost;
		int32 Attack;
		int32 Health;
		bool bSpell;
		bool bCharge;
		int32 Shield;
		const TCHAR* EffectId;
		int32 EffectMagnitude;
		const TCHAR* TargetKindId;
		const TCHAR* TriggerId;
		int32 TriggerMagnitude;
		const TCHAR* RulesText;
	};

	const FCardSeed GCardSeeds[] =
	{
		// —— 玩家起始 12 张（第 5.2 节）——
		{ TEXT("Drunk"), TEXT("醉鬼"), 1, 1, 3, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Hound"), TEXT("猎犬"), 1, 2, 1, false, true, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("冲锋") },
		{ TEXT("Thug"), TEXT("打手"), 2, 3, 2, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("QuickBlade"), TEXT("快刀"), 2, 2, 2, false, true, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("冲锋") },
		{ TEXT("Veteran"), TEXT("老兵"), 3, 3, 4, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Statue"), TEXT("石像"), 3, 1, 6, false, false, 2, nullptr, 0, nullptr, nullptr, 0, TEXT("护盾 2") },
		{ TEXT("Blacksmith"), TEXT("铁匠"), 2, 2, 3, false, false, 1, nullptr, 0, nullptr, nullptr, 0, TEXT("护盾 1") },
		{ TEXT("Gambler"), TEXT("赌棍"), 2, 1, 3, false, false, 0, nullptr, 0, nullptr, TEXT("OwnerTurnStart"), 1, TEXT("每个己方回合开始攻击 +1") },
		{ TEXT("Whetstone"), TEXT("磨刀"), 1, 0, 0, true, false, 0, TEXT("BuffAttack"), 2, TEXT("FriendlyMinion"), nullptr, 0, TEXT("选己方一张牌 攻击 +2（永久）") },
		{ TEXT("IronWall"), TEXT("铁壁"), 1, 0, 0, true, false, 0, TEXT("GrantShield"), 3, TEXT("FriendlyMinion"), nullptr, 0, TEXT("选己方一张牌 获得护盾 3") },
		{ TEXT("Trap"), TEXT("陷阱"), 2, 0, 0, true, false, 0, TEXT("DamageEnemyMinion"), 3, TEXT("EnemyMinion"), nullptr, 0, TEXT("选一条有敌方牌的路 对该牌造成 3 点伤害") },
		{ TEXT("RollTheDice"), TEXT("赌一把"), 1, 0, 0, true, false, 0, TEXT("DrawCards"), 2, TEXT("None"), nullptr, 0, TEXT("抽 2 张") },

		// —— 战后奖励 6 张（第 5.3 节）——
		{ TEXT("Swordsman"), TEXT("剑客"), 3, 4, 3, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("ShieldGuard"), TEXT("盾卫"), 2, 1, 5, false, false, 3, nullptr, 0, nullptr, nullptr, 0, TEXT("护盾 3") },
		{ TEXT("Outlaw"), TEXT("亡命徒"), 1, 3, 1, false, true, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("冲锋") },
		{ TEXT("FireOil"), TEXT("火油"), 2, 0, 0, true, false, 0, TEXT("DamageEnemyMinion"), 4, TEXT("EnemyMinion"), nullptr, 0, TEXT("选一条有敌方牌的路 对该牌造成 4 点伤害") },
		{ TEXT("WarBanner"), TEXT("军旗"), 2, 0, 0, true, false, 0, TEXT("BuffAttack"), 1, TEXT("AllFriendlyMinions"), nullptr, 0, TEXT("己方场上所有牌攻击 +1（永久）") },
		{ TEXT("OldGambler"), TEXT("老赌徒"), 4, 5, 5, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },

		// —— 对手牌组 9 张（第 6.1–6.3 节）——
		{ TEXT("LedgerApprentice"), TEXT("账房学徒"), 1, 1, 2, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("LedgerThug"), TEXT("账房打手"), 2, 2, 2, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Collector"), TEXT("收款人"), 3, 2, 4, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Cleaver"), TEXT("屠刀"), 1, 3, 1, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Bull"), TEXT("蛮牛"), 2, 4, 2, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Hook"), TEXT("挂钩"), 2, 2, 1, false, true, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("冲锋") },
		{ TEXT("IronLedger"), TEXT("铁账"), 2, 1, 5, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Tapper"), TEXT("抽头"), 3, 2, 6, false, false, 0, nullptr, 0, nullptr, nullptr, 0, TEXT("") },
		{ TEXT("Chip"), TEXT("筹码"), 1, 1, 3, false, false, 1, nullptr, 0, nullptr, nullptr, 0, TEXT("护盾 1") },
	};

	bool IsStarterCard(const TCHAR* Id)
	{
		static const TCHAR* StarterIds[] =
		{
			TEXT("Drunk"), TEXT("Hound"), TEXT("Thug"), TEXT("QuickBlade"), TEXT("Veteran"), TEXT("Statue"),
			TEXT("Blacksmith"), TEXT("Gambler"), TEXT("Whetstone"), TEXT("IronWall"), TEXT("Trap"), TEXT("RollTheDice")
		};

		for (const TCHAR* StarterId : StarterIds)
		{
			if (FCString::Stricmp(Id, StarterId) == 0)
			{
				return true;
			}
		}
		return false;
	}

	void FillDeck(TArray<FName>& OutDeck, const TCHAR* Id, int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutDeck.Add(FName(Id));
		}
	}

	FString PackageFile(const TCHAR* PackageName)
	{
		return FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	}

	bool SaveTable(UPackage* Package, UDataTable* Table, const TCHAR* PackageName)
	{
		const FString FileName = PackageFile(PackageName);
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		return UPackage::SavePackage(Package, Table, *FileName, SaveArgs);
	}
}

bool FTLWEditorSeedTables::RunTest(const FString& Parameters)
{
	const TCHAR* CardPackageName = TEXT("/Game/Data/DT_Cards");
	const TCHAR* OpponentPackageName = TEXT("/Game/Data/DT_Opponents");
	const TCHAR* RewardPackageName = TEXT("/Game/Data/DT_Rewards");

	// —— 卡表 ——
	UPackage* CardPackage = CreatePackage(CardPackageName);
	UDataTable* CardTable = NewObject<UDataTable>(CardPackage, TEXT("DT_Cards"), RF_Public | RF_Standalone);
	if (!TestNotNull(TEXT("卡表对象创建成功"), CardTable))
	{
		return false;
	}
	CardTable->RowStruct = FTLWCardTableRow::StaticStruct();

	for (const FCardSeed& Seed : GCardSeeds)
	{
		FTLWCardTableRow Row;
		Row.CardId = Seed.Id;
		Row.bStarter = IsStarterCard(Seed.Id);
		Row.DisplayName = Seed.DisplayName;
		Row.Cost = Seed.Cost;
		Row.Attack = Seed.Attack;
		Row.Health = Seed.Health;
		Row.bSpell = Seed.bSpell;
		Row.bCharge = Seed.bCharge;
		Row.Shield = Seed.Shield;
		Row.EffectId = Seed.EffectId != nullptr ? FName(Seed.EffectId) : NAME_None;
		Row.EffectMagnitude = Seed.EffectMagnitude;
		Row.TargetKindId = Seed.TargetKindId != nullptr ? FName(Seed.TargetKindId) : NAME_None;
		Row.TriggerId = Seed.TriggerId != nullptr ? FName(Seed.TriggerId) : NAME_None;
		Row.TriggerMagnitude = Seed.TriggerMagnitude;
		Row.RulesText = Seed.RulesText;
		CardTable->AddRow(FName(Seed.Id), Row);
	}
	TestEqual(TEXT("卡表 27 行"), CardTable->GetRowNames().Num(), 27);

	int32 StarterCount = 0;
	for (const FName& RowName : CardTable->GetRowNames())
	{
		const FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(RowName, TEXT("Seed(starter count)"), false);
		if (Row != nullptr && Row->bStarter)
		{
			++StarterCount;
		}
	}
	TestEqual(TEXT("起始牌组标记 12 张"), StarterCount, 12);
	CardPackage->MarkPackageDirty();
	TestTrue(TEXT("卡表存盘成功"), SaveTable(CardPackage, CardTable, CardPackageName));

	// —— 人格表 ——
	UPackage* OpponentPackage = CreatePackage(OpponentPackageName);
	UDataTable* OpponentTable = NewObject<UDataTable>(OpponentPackage, TEXT("DT_Opponents"), RF_Public | RF_Standalone);
	if (!TestNotNull(TEXT("人格表对象创建成功"), OpponentTable))
	{
		return false;
	}
	OpponentTable->RowStruct = FTLWOpponentTableRow::StaticStruct();

	FTLWOpponentTableRow Accountant;
	Accountant.MatchOrder = 1;
	Accountant.ProfileId = TEXT("Accountant");
	Accountant.DisplayName = TEXT("账房先生");
	Accountant.RulesText = TEXT("教学局：没有专属规则");
	Accountant.OpeningScale = 0;
	Accountant.EnergyPerTurn = 3;
	Accountant.RuleId = TEXT("None");
	FillDeck(Accountant.DeckCardIds, TEXT("LedgerApprentice"), 4);
	FillDeck(Accountant.DeckCardIds, TEXT("LedgerThug"), 5);
	FillDeck(Accountant.DeckCardIds, TEXT("Collector"), 3);
	Accountant.Aggression = 0.5f;
	Accountant.EmptyLanePreference = 0.5f;
	Accountant.BlockPreference = 0.5f;
	OpponentTable->AddRow(TEXT("Accountant"), Accountant);

	FTLWOpponentTableRow Butcher;
	Butcher.MatchOrder = 2;
	Butcher.ProfileId = TEXT("Butcher");
	Butcher.DisplayName = TEXT("屠夫");
	Butcher.RulesText = TEXT("镐头：每第 2 个对手回合结束 摧毁你场上攻击加生命最高的一张（并列取最左）");
	Butcher.OpeningScale = -1;
	Butcher.EnergyPerTurn = 4;
	Butcher.RuleId = TEXT("Pickaxe");
	FillDeck(Butcher.DeckCardIds, TEXT("Cleaver"), 5);
	FillDeck(Butcher.DeckCardIds, TEXT("Bull"), 4);
	FillDeck(Butcher.DeckCardIds, TEXT("Hook"), 3);
	Butcher.Aggression = 0.9f;
	Butcher.EmptyLanePreference = 0.9f;
	Butcher.BlockPreference = 0.2f;
	OpponentTable->AddRow(TEXT("Butcher"), Butcher);

	FTLWOpponentTableRow Dealer;
	Dealer.MatchOrder = 3;
	Dealer.ProfileId = TEXT("Dealer");
	Dealer.DisplayName = TEXT("庄家");
	Dealer.RulesText = TEXT("抽成：你的空路造成的刻度推动量翻倍");
	Dealer.OpeningScale = -2;
	Dealer.EnergyPerTurn = 5;
	Dealer.RuleId = TEXT("Cut");
	FillDeck(Dealer.DeckCardIds, TEXT("IronLedger"), 5);
	FillDeck(Dealer.DeckCardIds, TEXT("Tapper"), 4);
	FillDeck(Dealer.DeckCardIds, TEXT("Chip"), 3);
	Dealer.Aggression = 0.3f;
	Dealer.EmptyLanePreference = 0.2f;
	Dealer.BlockPreference = 0.9f;
	OpponentTable->AddRow(TEXT("Dealer"), Dealer);

	TestEqual(TEXT("人格表 3 行"), OpponentTable->GetRowNames().Num(), 3);
	OpponentPackage->MarkPackageDirty();
	TestTrue(TEXT("人格表存盘成功"), SaveTable(OpponentPackage, OpponentTable, OpponentPackageName));

	// —— 奖励池表 ——
	UPackage* RewardPackage = CreatePackage(RewardPackageName);
	UDataTable* RewardTable = NewObject<UDataTable>(RewardPackage, TEXT("DT_Rewards"), RF_Public | RF_Standalone);
	if (!TestNotNull(TEXT("奖励表对象创建成功"), RewardTable))
	{
		return false;
	}
	RewardTable->RowStruct = FTLWRewardTableRow::StaticStruct();

	for (const TCHAR* RewardId : { TEXT("Swordsman"), TEXT("ShieldGuard"), TEXT("Outlaw"), TEXT("FireOil"), TEXT("WarBanner"), TEXT("OldGambler") })
	{
		FTLWRewardTableRow Row;
		Row.CardId = RewardId;
		RewardTable->AddRow(FName(RewardId), Row);
	}
	TestEqual(TEXT("奖励表 6 行"), RewardTable->GetRowNames().Num(), 6);
	RewardPackage->MarkPackageDirty();
	TestTrue(TEXT("奖励表存盘成功"), SaveTable(RewardPackage, RewardTable, RewardPackageName));

	TestTrue(TEXT("DT_Cards 已落盘"), IFileManager::Get().FileExists(*PackageFile(CardPackageName)));
	TestTrue(TEXT("DT_Opponents 已落盘"), IFileManager::Get().FileExists(*PackageFile(OpponentPackageName)));
	TestTrue(TEXT("DT_Rewards 已落盘"), IFileManager::Get().FileExists(*PackageFile(RewardPackageName)));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
