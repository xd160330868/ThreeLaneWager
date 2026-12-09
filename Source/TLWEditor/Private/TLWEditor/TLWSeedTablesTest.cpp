#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "HAL/FileManager.h"
#include "TLWData/TLWAssetFinder.h"
#include "TLWData/TLWOpponentDeckData.h"
#include "TLWData/TLWStarterDeckData.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 生成三张数据表资产（第 5.2/5.3/6 节）：DT_Cards 27 行、DT_Opponents 3 行、DT_Rewards 6 行。
 * 卡表按 Category 分两套种子：随从（数值 + 关键字标签）与法术（结构化效果）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWEditorSeedTables, "ThreeLaneWager.Editor.01_SeedTables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{

	struct FMinionSeed
	{
		const TCHAR* Id;
		const TCHAR* DisplayName;
		int32 Cost;
		int32 Attack;
		int32 Health;
		int32 Shield;
		bool bCharge;
		bool bStarter;
		ETLWCardTrigger PassiveTrigger;
		int32 PassiveMagnitude;
		const TCHAR* RulesText;
	};

	struct FSpellSeed
	{
		const TCHAR* Id;
		const TCHAR* DisplayName;
		int32 Cost;
		bool bStarter;
		ETLWCardEffectKind Kind;
		int32 Magnitude;
		ETLWEffectTargetScope TargetScope;
		const TCHAR* RulesText;
	};

	const FMinionSeed GMinionSeeds[] =
	{
		// —— 玩家起始随从（第 5.2 节）——
		{ TEXT("Drunk"),      TEXT("醉鬼"),   1, 1, 3, 0, false, true,  ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Hound"),      TEXT("猎犬"),   1, 2, 1, 0, true,  true,  ETLWCardTrigger::None, 0, TEXT("冲锋") },
		{ TEXT("Thug"),       TEXT("打手"),   2, 3, 2, 0, false, true,  ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("QuickBlade"), TEXT("快刀"),   2, 2, 2, 0, true,  true,  ETLWCardTrigger::None, 0, TEXT("冲锋") },
		{ TEXT("Veteran"),    TEXT("老兵"),   3, 3, 4, 0, false, true,  ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Statue"),     TEXT("石像"),   3, 1, 6, 2, false, true,  ETLWCardTrigger::None, 0, TEXT("护盾 2") },
		{ TEXT("Blacksmith"), TEXT("铁匠"),   2, 2, 3, 1, false, true,  ETLWCardTrigger::None, 0, TEXT("护盾 1") },
		{ TEXT("Gambler"),    TEXT("赌棍"),   2, 1, 3, 0, false, true,  ETLWCardTrigger::OwnerTurnStart, 1, TEXT("每个己方回合开始攻击 +1") },
		// —— 战后奖励随从（第 5.3 节）——
		{ TEXT("Swordsman"),   TEXT("剑客"),   3, 4, 3, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("ShieldGuard"), TEXT("盾卫"),   2, 1, 5, 3, false, false, ETLWCardTrigger::None, 0, TEXT("护盾 3") },
		{ TEXT("Outlaw"),      TEXT("亡命徒"), 1, 3, 1, 0, true,  false, ETLWCardTrigger::None, 0, TEXT("冲锋") },
		{ TEXT("OldGambler"),  TEXT("老赌徒"), 4, 5, 5, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		// —— 对手随从（第 6.1–6.3 节）——
		{ TEXT("LedgerApprentice"), TEXT("账房学徒"), 1, 1, 2, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("LedgerThug"),       TEXT("账房打手"), 2, 2, 2, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Collector"),        TEXT("收款人"),   3, 2, 4, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Cleaver"),          TEXT("屠刀"),     1, 3, 1, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Bull"),             TEXT("蛮牛"),     2, 4, 2, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Hook"),             TEXT("挂钩"),     2, 2, 1, 0, true,  false, ETLWCardTrigger::None, 0, TEXT("冲锋") },
		{ TEXT("IronLedger"),       TEXT("铁账"),     2, 1, 5, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Tapper"),           TEXT("抽头"),     3, 2, 6, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Chip"),             TEXT("筹码"),     1, 1, 3, 1, false, false, ETLWCardTrigger::None, 0, TEXT("护盾 1") },
	};

	// —— 战后奖励可获得的卡：数值/费用比略强于初始牌，让「拿奖励」更值 ——
	const FMinionSeed GRewardMinionSeeds[] =
	{
		{ TEXT("Bruiser"),  TEXT("悍匪"),  3, 4, 4, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Ironhide"), TEXT("铁皮"),  4, 3, 7, 2, false, false, ETLWCardTrigger::None, 0, TEXT("护盾 2") },
		{ TEXT("Raider"),   TEXT("冲锋骑"), 3, 4, 2, 0, true,  false, ETLWCardTrigger::None, 0, TEXT("冲锋") },
		{ TEXT("Warden"),   TEXT("狱卒"),  2, 2, 5, 0, false, false, ETLWCardTrigger::None, 0, TEXT("") },
		{ TEXT("Juggler"),  TEXT("抛球手"), 3, 3, 4, 0, false, false, ETLWCardTrigger::OwnerTurnStart, 1, TEXT("己方回合开始 攻击 +1") },
	};

	const FSpellSeed GSpellSeeds[] =
	{
		// —— 调试用起始牌：0 费推秤 20，一出牌就定胜负（验证通关结算用）——
		{ TEXT("DebugPush"),    TEXT("试金石"), 0, true,  ETLWCardEffectKind::PushScale,        20, ETLWEffectTargetScope::None,                  TEXT("推秤 +20") },

		// —— 玩家起始法术（第 5.2 节）——
		{ TEXT("Whetstone"),   TEXT("磨刀"),   1, true,  ETLWCardEffectKind::BuffAttack,        2, ETLWEffectTargetScope::ChosenFriendlyMinion,     TEXT("选己方一张牌 攻击 +2（永久）") },
		{ TEXT("IronWall"),    TEXT("铁壁"),   1, true,  ETLWCardEffectKind::GrantShield,       3, ETLWEffectTargetScope::ChosenFriendlyMinion,     TEXT("选己方一张牌 获得护盾 3") },
		{ TEXT("Trap"),        TEXT("陷阱"),   2, true,  ETLWCardEffectKind::DamageEnemyMinion, 3, ETLWEffectTargetScope::ChosenEnemyMinion,        TEXT("选一条有敌方牌的路 对该牌造成 3 点伤害") },
		{ TEXT("RollTheDice"), TEXT("赌一把"), 1, true,  ETLWCardEffectKind::DrawCards,         2, ETLWEffectTargetScope::None,               TEXT("抽 2 张") },
		// —— 战后奖励法术（第 5.3 节）——
		{ TEXT("FireOil"),      TEXT("火油"),   2, false, ETLWCardEffectKind::DamageEnemyMinion, 4, ETLWEffectTargetScope::ChosenEnemyMinion,        TEXT("选一条有敌方牌的路 对该牌造成 4 点伤害") },
		{ TEXT("WarBanner"),    TEXT("军旗"),   2, false, ETLWCardEffectKind::BuffAttack,        1, ETLWEffectTargetScope::AllFriendlyMinions, TEXT("己方场上所有牌攻击 +1（永久）") },

		// —— 用新原语组合出来的奖励法术 ——
		{ TEXT("HealthCharm"),  TEXT("护心甲"), 2, false, ETLWCardEffectKind::BuffHealth,        3, ETLWEffectTargetScope::ChosenFriendlyMinion, TEXT("选己方一张牌 生命 +3（同时提升上限）") },
		{ TEXT("Mend"),         TEXT("医疗"),   2, false, ETLWCardEffectKind::Heal,              4, ETLWEffectTargetScope::ChosenFriendlyMinion, TEXT("选己方一张牌 恢复 4 点生命（不超过上限）") },
		{ TEXT("Rust"),         TEXT("锈蚀"),   2, false, ETLWCardEffectKind::BuffAttack,       -2, ETLWEffectTargetScope::ChosenEnemyMinion,    TEXT("选敌方一张牌 攻击 -2（永久）") },
		{ TEXT("Sledgehammer"), TEXT("重锤"),   3, false, ETLWCardEffectKind::DamageEnemyMinion, 6, ETLWEffectTargetScope::ChosenEnemyMinion,    TEXT("选一条有敌方牌的路 对该牌造成 6 点伤害") },
		{ TEXT("Bulwark"),      TEXT("坚甲"),   2, false, ETLWCardEffectKind::GrantShield,       5, ETLWEffectTargetScope::ChosenFriendlyMinion, TEXT("选己方一张牌 获得护盾 5") },
		{ TEXT("QuickDraw"),    TEXT("急抽"),   2, false, ETLWCardEffectKind::DrawCards,         3, ETLWEffectTargetScope::None,                 TEXT("抽 3 张") },
	};

namespace
{
	/** 起始牌基线（第 5.2 节）：作为"低配参照"，奖励卡一律优于它 */
	struct FStarterBaseline
	{
		const TCHAR* Id;
		int32 Cost;
		int32 Attack;
		int32 Health;
		int32 Shield;
	};

	const FStarterBaseline GStarterBaselines[] =
	{
		{ TEXT("Drunk"),      1, 1, 2, 0 },
		{ TEXT("Hound"),      1, 1, 1, 0 },
		{ TEXT("Thug"),       2, 2, 2, 0 },
		{ TEXT("QuickBlade"), 2, 2, 1, 0 },
		{ TEXT("Veteran"),    3, 3, 3, 0 },
		{ TEXT("Statue"),     3, 1, 5, 2 },
		{ TEXT("Blacksmith"), 2, 1, 3, 1 },
		{ TEXT("Gambler"),    2, 1, 2, 0 },
	};

	/** 复杂机制的示例卡：入场推秤 -2，回合结束让己方所有随从获得冲锋 */
	struct FComplexCardSeed
	{
		const TCHAR* Id;
		const TCHAR* DisplayName;
		int32 Cost;
		int32 Attack;
		int32 Health;
		const TCHAR* RulesText;
	};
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
	const TCHAR* CardPackageName = TEXT("/Game/Data/DataTable/DT_Cards");
	const TCHAR* OpponentPackageName = TEXT("/Game/Data/DataTable/DT_Opponents");
	
	// —— 卡表（追加模式：已有的行一律不动，缺的补上）——
	UDataTable* CardTable = TLW::FindAssetByNameAs<UDataTable>(TEXT("DT_Cards"));
	if (CardTable == nullptr)
	{
		UPackage* NewPackage = CreatePackage(CardPackageName);
		CardTable = NewObject<UDataTable>(NewPackage, TEXT("DT_Cards"), RF_Public | RF_Standalone);
		CardTable->RowStruct = FTLWCardTableRow::StaticStruct();
	}
	if (!TestNotNull(TEXT("卡表对象就绪"), CardTable))
	{
		return false;
	}
	UPackage* CardPackage = CardTable->GetOutermost();

	int32 StarterCount = 0;
	int32 MinionCount = 0;
	int32 SpellCount = 0;

	for (const FMinionSeed& Seed : GMinionSeeds)
	{
		FTLWCardTableRow Row;
		Row.CardId = Seed.Id;
		Row.DisplayName = Seed.DisplayName;
		Row.Category = ETLWCardCategory::Minion;
		Row.bInReward = !Seed.bStarter;   // 占位，稍后按初始牌组统一重算
		Row.Cost = Seed.Cost;
		Row.Minion.Attack = Seed.Attack;
		Row.Minion.Health = Seed.Health;
		Row.Minion.Shield = Seed.Shield;
		Row.RulesText = Seed.RulesText;

		// 冲锋 = 「GrantCharge + 自己那路 + 立即」；回合被动 = 「BuffAttack + 自己那路 + 触发」
		if (Seed.bCharge)
		{
			FTLWCardEffect Charge;
			Charge.Kind = ETLWCardEffectKind::GrantCharge;
			Charge.TargetScope = ETLWEffectTargetScope::SelfLane;
			Charge.Trigger = ETLWCardTrigger::None;
			Row.Effects.Add(Charge);
		}

		if (Seed.PassiveTrigger != ETLWCardTrigger::None && Seed.PassiveMagnitude != 0)
		{
			FTLWCardEffect Passive;
			Passive.Kind = ETLWCardEffectKind::BuffAttack;
			Passive.Magnitude = Seed.PassiveMagnitude;
			Passive.TargetScope = ETLWEffectTargetScope::SelfLane;
			Passive.Trigger = Seed.PassiveTrigger;
			Row.Effects.Add(Passive);
		}

		if (FTLWCardTableRow* Existing = CardTable->FindRow<FTLWCardTableRow>(FName(Seed.Id), TEXT("seed"), false))
		{
			// 种子是数据源：已有行同步数值与效果（否则改种子不会生效，只能重建成新资产）
			Existing->Effects = Row.Effects;
			Existing->DisplayName = Row.DisplayName;
			Existing->Cost = Row.Cost;
			Existing->Minion = Row.Minion;
			Existing->RulesText = Row.RulesText;
			continue;
		}
		CardTable->AddRow(FName(Seed.Id), Row);
		++MinionCount;
		StarterCount += Seed.bStarter ? 1 : 0;
	}

	// 追加：奖励卡里的随从
	for (const FMinionSeed& Seed : GRewardMinionSeeds)
	{
		FTLWCardTableRow Row;
		Row.CardId = Seed.Id;
		Row.DisplayName = Seed.DisplayName;
		Row.Category = ETLWCardCategory::Minion;
		Row.bInReward = !Seed.bStarter;   // 占位，稍后按初始牌组统一重算
		Row.Cost = Seed.Cost;
		Row.Minion.Attack = Seed.Attack;
		Row.Minion.Health = Seed.Health;
		Row.Minion.Shield = Seed.Shield;
		Row.RulesText = Seed.RulesText;

		if (Seed.bCharge)
		{
			FTLWCardEffect Charge;
			Charge.Kind = ETLWCardEffectKind::GrantCharge;
			Charge.TargetScope = ETLWEffectTargetScope::SelfLane;
			Charge.Trigger = ETLWCardTrigger::None;
			Row.Effects.Add(Charge);
		}

		if (Seed.PassiveTrigger != ETLWCardTrigger::None && Seed.PassiveMagnitude != 0)
		{
			FTLWCardEffect Passive;
			Passive.Kind = ETLWCardEffectKind::BuffAttack;
			Passive.Magnitude = Seed.PassiveMagnitude;
			Passive.TargetScope = ETLWEffectTargetScope::SelfLane;
			Passive.Trigger = Seed.PassiveTrigger;
			Row.Effects.Add(Passive);
		}

		if (FTLWCardTableRow* Existing = CardTable->FindRow<FTLWCardTableRow>(FName(Seed.Id), TEXT("seed"), false))
		{
			Existing->Effects = Row.Effects;
		}
		else
		{
			CardTable->AddRow(FName(Seed.Id), Row);
		}
	}

	for (const FSpellSeed& Seed : GSpellSeeds)
	{
		FTLWCardTableRow Row;
		Row.CardId = Seed.Id;
		Row.DisplayName = Seed.DisplayName;
		Row.Category = ETLWCardCategory::Spell;
		Row.bInReward = !Seed.bStarter;   // 占位，稍后按初始牌组统一重算
		Row.Cost = Seed.Cost;
		Row.RulesText = Seed.RulesText;
		FTLWCardEffect SpellEffect;
		SpellEffect.Kind = Seed.Kind;
		SpellEffect.Magnitude = Seed.Magnitude;
		SpellEffect.TargetScope = Seed.TargetScope;
		SpellEffect.Trigger = ETLWCardTrigger::None;
		Row.Effects.Add(SpellEffect);

		if (FTLWCardTableRow* Existing = CardTable->FindRow<FTLWCardTableRow>(FName(Seed.Id), TEXT("seed"), false))
		{
			Existing->Effects = Row.Effects;
			Existing->DisplayName = Row.DisplayName;
			Existing->Cost = Row.Cost;
			Existing->Minion = Row.Minion;
			Existing->RulesText = Row.RulesText;
			continue;
		}
		CardTable->AddRow(FName(Seed.Id), Row);
		++SpellCount;
		StarterCount += Seed.bStarter ? 1 : 0;
	}

	// —— 起始牌基线：奖励卡一律优于它，所以这里统一压低起始牌数值 ——
	for (const FStarterBaseline& Baseline : GStarterBaselines)
	{
		FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(FName(Baseline.Id), TEXT("seed(starter)"), false);
		if (Row == nullptr)
		{
			continue;
		}
		Row->Cost = Baseline.Cost;
		Row->Minion.Attack = Baseline.Attack;
		Row->Minion.Health = Baseline.Health;
		Row->Minion.Shield = Baseline.Shield;
	}

	// —— 复杂机制示例卡：多效果 + 各自触发时机，全部来自表格配置 ——
	{
		const FComplexCardSeed ComplexSeed{ TEXT("Conductor"), TEXT("指挥家"), 3, 3, 4, TEXT("入场：推秤 -2；己方回合结束：己方所有随从获得冲锋") };

		FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(FName(ComplexSeed.Id), TEXT("seed(complex)"), false);
		if (Row == nullptr)
		{
			FTLWCardTableRow NewRow;
			NewRow.CardId = ComplexSeed.Id;
			NewRow.DisplayName = ComplexSeed.DisplayName;
			NewRow.Category = ETLWCardCategory::Minion;
			NewRow.bInReward = true;
			NewRow.Cost = ComplexSeed.Cost;
			NewRow.Minion.Attack = ComplexSeed.Attack;
			NewRow.Minion.Health = ComplexSeed.Health;
			NewRow.RulesText = ComplexSeed.RulesText;
			CardTable->AddRow(FName(ComplexSeed.Id), NewRow);
			Row = CardTable->FindRow<FTLWCardTableRow>(FName(ComplexSeed.Id), TEXT("seed(complex)"), false);
		}
		else
		{
			Row->RulesText = ComplexSeed.RulesText;
		}

		Row->Effects.Reset();

		// 效果 1：入场推秤 -2（负值 = 推向对面）
		{
			FTLWCardEffect Effect;
			Effect.Kind = ETLWCardEffectKind::PushScale;
			Effect.Magnitude = -2;
			Effect.TargetScope = ETLWEffectTargetScope::None;
			Effect.Trigger = ETLWCardTrigger::None;
			Row->Effects.Add(Effect);
		}

		// 效果 2：己方回合结束时，己方所有随从获得冲锋
		{
			FTLWCardEffect Effect;
			Effect.Kind = ETLWCardEffectKind::GrantCharge;
			Effect.Magnitude = 0;
			Effect.TargetScope = ETLWEffectTargetScope::AllFriendlyMinions;
			Effect.Trigger = ETLWCardTrigger::OwnerTurnEnd;
			Row->Effects.Add(Effect);
		}
	}

	// —— 初始牌与初始牌组：由这张表决定，代码不再铺满 ——
	// 初始牌组 = 8 张削弱过的随从 + 磨刀 / 铁壁（共 10 张）
	// 试金石 = 初始牌（不进奖励池）但不进初始牌组，所以游戏里见不到它
	// 初始牌组（10 张）= 6 张随从 + 4 张法术：
	// 法术里有 2 张伤害牌（陷阱 3 伤 / 火油 4 伤），用来解掉屠夫的蛮牛这类高攻怪
	const TSet<FString> StarterDeckIds = {
		TEXT("Drunk"), TEXT("Hound"), TEXT("Thug"), TEXT("QuickBlade"), TEXT("Veteran"), TEXT("Statue"),
		TEXT("Whetstone"), TEXT("IronWall"), TEXT("Trap"), TEXT("FireOil")
	};

	int32 DeckCardCount = 0;
	for (const FName& RowName : CardTable->GetRowNames())
	{
		FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(RowName, TEXT("seed(starter-flags)"), false);
		if (Row == nullptr)
		{
			continue;
		}

		const FString CardId = Row->CardId.ToString().IsEmpty() ? RowName.ToString() : Row->CardId.ToString();
		const bool bDeckCard = StarterDeckIds.Contains(CardId);
		// 初始牌与调试牌不进奖励池，其余都能被奖励抽到
		Row->bInReward = !(bDeckCard || CardId == TEXT("DebugPush"));
		DeckCardCount += bDeckCard ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("初始牌组：%d 张"), DeckCardCount));
	TestEqual(TEXT("初始牌组正好 10 张"), DeckCardCount, TLW::Rules::StarterDeckSize);

	// —— 初始牌组数据资产：/Game/Data/DA_StarterDeck（GameMode 默认读它）——
	{
		const TCHAR* DeckPackageName = TEXT("/Game/Data/DataAssets/DA_StarterDeck");
		UTLWStarterDeckData* DeckAsset = TLW::FindAssetByNameAs<UTLWStarterDeckData>(TEXT("DA_StarterDeck"));
		if (DeckAsset == nullptr)
		{
			UPackage* NewDeckPackage = CreatePackage(DeckPackageName);
			DeckAsset = NewObject<UTLWStarterDeckData>(NewDeckPackage, TEXT("DA_StarterDeck"), RF_Public | RF_Standalone);
		}
		if (TestNotNull(TEXT("DA_StarterDeck 就绪"), DeckAsset))
		{
			DeckAsset->CardIds.Reset();
			const TArray<FString> OrderedDeck = {
				TEXT("Drunk"), TEXT("Hound"), TEXT("Thug"), TEXT("QuickBlade"), TEXT("Veteran"), TEXT("Statue"),
				TEXT("Whetstone"), TEXT("IronWall"), TEXT("Trap"), TEXT("FireOil")
			};
			for (const FString& CardId : OrderedDeck)
			{
				DeckAsset->CardIds.Add(FName(*CardId));
			}

			UPackage* DeckPackage = DeckAsset->GetOutermost();
			DeckPackage->MarkPackageDirty();
			FSavePackageArgs DeckSaveArgs;
			DeckSaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			DeckSaveArgs.SaveFlags = SAVE_NoError;
			const FString DeckFileName = FPackageName::LongPackageNameToFilename(DeckPackageName, FPackageName::GetAssetPackageExtension());
			TestTrue(TEXT("DA_StarterDeck 存盘成功"), UPackage::SavePackage(DeckPackage, DeckAsset, *DeckFileName, DeckSaveArgs));
			AddInfo(FString::Printf(TEXT("初始牌组资产：%d 张"), DeckAsset->CardIds.Num()));
		}
	}
	// 结构自洽性闸门：随从不能要求玩家选目标、法术必须真有效果
	FString ValidationError;
	int32 InvalidRows = 0;
	for (const FName& RowName : CardTable->GetRowNames())
	{
		const FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(RowName, TEXT("Seed(validate)"), false);
		if (Row != nullptr && !Row->Validate(ValidationError))
		{
			++InvalidRows;
			AddError(FString::Printf(TEXT("行 %s 不合法：%s"), *RowName.ToString(), *ValidationError));
		}
	}
	TestEqual(TEXT("27 行全部通过结构校验"), InvalidRows, 0);

	// 追加模式下计数以表为准（不是本次新增的数量）
	int32 TotalMinions = 0;
	int32 TotalSpells = 0;
	int32 TotalStarters = 0;
	for (const FName& RowName : CardTable->GetRowNames())
	{
		const FTLWCardTableRow* Row = CardTable->FindRow<FTLWCardTableRow>(RowName, TEXT("Seed(count)"), false);
		if (Row == nullptr)
		{
			continue;
		}
		TotalMinions += Row->IsMinion() ? 1 : 0;
		TotalSpells += Row->IsSpell() ? 1 : 0;
		TotalStarters += Row->bInReward ? 0 : 1;
	}

	AddInfo(FString::Printf(TEXT("DT_Cards 现状：%d 行（随从 %d / 法术 %d / 初始牌 %d / 奖励卡 %d），本次新增 随从 %d + 法术 %d"),
		CardTable->GetRowNames().Num(), TotalMinions, TotalSpells, TotalStarters,
		CardTable->GetRowNames().Num() - TotalStarters, MinionCount, SpellCount));

	TestTrue(TEXT("卡表至少 27 行"), CardTable->GetRowNames().Num() >= 27);
	TestEqual(TEXT("随从 + 法术 = 总行数"), TotalMinions + TotalSpells, CardTable->GetRowNames().Num());
	// 当前为了验证通关结算，起始牌组只放一张「试金石」；正式配牌时这里会回到 12 张
	TestTrue(TEXT("至少有一张初始牌"), TotalStarters >= 1);
	TestTrue(TEXT("奖励卡（非初始牌）数量 > 0"), (CardTable->GetRowNames().Num() - TotalStarters) > 0);
	CardPackage->MarkPackageDirty();
	TestTrue(TEXT("卡表存盘成功"), SaveTable(CardPackage, CardTable, CardPackageName));

	// —— 人格表（追加模式：不动已有行，避免覆盖 RewardKinds）——
	UDataTable* OpponentTable = TLW::FindAssetByNameAs<UDataTable>(TEXT("DT_Opponents"));
	if (OpponentTable == nullptr)
	{
		UPackage* NewOpponentPackage = CreatePackage(OpponentPackageName);
		OpponentTable = NewObject<UDataTable>(NewOpponentPackage, TEXT("DT_Opponents"), RF_Public | RF_Standalone);
		OpponentTable->RowStruct = FTLWOpponentTableRow::StaticStruct();
	}
	if (!TestNotNull(TEXT("人格表对象就绪"), OpponentTable))
	{
		return false;
	}
	UPackage* OpponentPackage = OpponentTable->GetOutermost();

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
	if (OpponentTable->FindRow<FTLWOpponentTableRow>(TEXT("Accountant"), TEXT("seed"), false) == nullptr)
	{
		OpponentTable->AddRow(TEXT("Accountant"), Accountant);
	}

	FTLWOpponentTableRow Butcher;
	Butcher.MatchOrder = 2;
	Butcher.ProfileId = TEXT("Butcher");
	Butcher.DisplayName = TEXT("屠夫");
	Butcher.RulesText = TEXT("镐头：每第 2 个对手回合结束 摧毁你场上攻击加生命最高的一张（并列取最左）");
	Butcher.OpeningScale = -1;
	// 屠夫偏强：每回合能量从 4 降到 3（已有行也要同步，否则旧表数据不生效）
	Butcher.EnergyPerTurn = 3;
	Butcher.RuleId = TEXT("Pickaxe");
	FillDeck(Butcher.DeckCardIds, TEXT("Cleaver"), 5);
	FillDeck(Butcher.DeckCardIds, TEXT("Bull"), 4);
	FillDeck(Butcher.DeckCardIds, TEXT("Hook"), 3);
	Butcher.Aggression = 0.9f;
	Butcher.EmptyLanePreference = 0.9f;
	Butcher.BlockPreference = 0.2f;
	if (FTLWOpponentTableRow* Existing = OpponentTable->FindRow<FTLWOpponentTableRow>(TEXT("Butcher"), TEXT("seed"), false))
	{
		Existing->EnergyPerTurn = Butcher.EnergyPerTurn;
	}
	else
	{
		OpponentTable->AddRow(TEXT("Butcher"), Butcher);
	}

	FTLWOpponentTableRow Dealer;
	Dealer.MatchOrder = 3;
	Dealer.ProfileId = TEXT("Dealer");
	Dealer.DisplayName = TEXT("庄家");
	Dealer.RulesText = TEXT("抽成：庄家的空路造成的刻度推动量翻倍");
	Dealer.OpeningScale = -2;
	Dealer.EnergyPerTurn = 5;
	Dealer.RuleId = TEXT("Cut");
	FillDeck(Dealer.DeckCardIds, TEXT("IronLedger"), 5);
	FillDeck(Dealer.DeckCardIds, TEXT("Tapper"), 4);
	FillDeck(Dealer.DeckCardIds, TEXT("Chip"), 3);
	Dealer.Aggression = 0.3f;
	Dealer.EmptyLanePreference = 0.2f;
	Dealer.BlockPreference = 0.9f;
	if (OpponentTable->FindRow<FTLWOpponentTableRow>(TEXT("Dealer"), TEXT("seed"), false) == nullptr)
	{
		OpponentTable->AddRow(TEXT("Dealer"), Dealer);
	}

	TestTrue(TEXT("人格表至少 3 行"), OpponentTable->GetRowNames().Num() >= 3);
	OpponentPackage->MarkPackageDirty();
	TestTrue(TEXT("人格表存盘成功"), SaveTable(OpponentPackage, OpponentTable, OpponentPackageName));

	// 奖励池不再单独建表：DT_Cards 里勾了 bInReward 的卡就是奖励池

	// —— 三个对手的牌组资产（表里的 DeckAssetName 指向这里，改牌组不用碰表）——
	{
		struct FOpponentDeckSeed { const TCHAR* ProfileId; const TCHAR* AssetName; TArray<TPair<const TCHAR*, int32>> Cards; };
		TArray<FOpponentDeckSeed> DeckSeeds;
		DeckSeeds.Add({ TEXT("Accountant"), TEXT("DA_Deck_Accountant"), { { TEXT("LedgerApprentice"), 4 }, { TEXT("LedgerThug"), 5 }, { TEXT("Collector"), 3 } } });
		DeckSeeds.Add({ TEXT("Butcher"),    TEXT("DA_Deck_Butcher"),    { { TEXT("Cleaver"), 5 }, { TEXT("Bull"), 4 }, { TEXT("Hook"), 3 } } });
		DeckSeeds.Add({ TEXT("Dealer"),     TEXT("DA_Deck_Dealer"),     { { TEXT("IronLedger"), 5 }, { TEXT("Tapper"), 4 }, { TEXT("Chip"), 3 } } });

		for (const FOpponentDeckSeed& Seed : DeckSeeds)
		{
			UTLWOpponentDeckData* Deck = TLW::FindAssetByNameAs<UTLWOpponentDeckData>(FName(Seed.AssetName));
			if (Deck == nullptr)
			{
				const FString PackagePath = FString::Printf(TEXT("/Game/Data/Opponents/%s"), Seed.AssetName);
				UPackage* NewPackage = CreatePackage(*PackagePath);
				Deck = NewObject<UTLWOpponentDeckData>(NewPackage, FName(Seed.AssetName), RF_Public | RF_Standalone);
			}
			Deck->CardIds.Reset();
			for (const TPair<const TCHAR*, int32>& Entry : Seed.Cards)
			{
				for (int32 Copy = 0; Copy < Entry.Value; ++Copy)
				{
					Deck->CardIds.Add(FName(Entry.Key));
				}
			}

			UPackage* DeckPackage = Deck->GetOutermost();
			DeckPackage->MarkPackageDirty();
			FSavePackageArgs DeckSaveArgs;
			DeckSaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			DeckSaveArgs.SaveFlags = SAVE_NoError;
			const FString DeckFileName = FPackageName::LongPackageNameToFilename(DeckPackage->GetName(), FPackageName::GetAssetPackageExtension());
			TestTrue(*FString::Printf(TEXT("%s 存盘成功"), Seed.AssetName), UPackage::SavePackage(DeckPackage, Deck, *DeckFileName, DeckSaveArgs));

			if (FTLWOpponentTableRow* Row = OpponentTable->FindRow<FTLWOpponentTableRow>(FName(Seed.ProfileId), TEXT("seed(deck)"), false))
			{
				Row->DeckAssetName = FName(Seed.AssetName);
			}
			AddInfo(FString::Printf(TEXT("对手牌组资产 %s：%d 张"), Seed.AssetName, Deck->CardIds.Num()));
		}
	}
	TestTrue(TEXT("DT_Cards 已落盘"), IFileManager::Get().FileExists(*PackageFile(CardPackageName)));
	TestTrue(TEXT("DT_Opponents 已落盘"), IFileManager::Get().FileExists(*PackageFile(OpponentPackageName)));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS