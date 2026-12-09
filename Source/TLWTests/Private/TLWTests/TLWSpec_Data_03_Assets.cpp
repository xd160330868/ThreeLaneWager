#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/DataTable.h"

#include "TLWData/TLWCardLibraryDataTable.h"
#include "TLWData/TLWStarterDeckData.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 三张真实数据表（/Game/Data）的内容校验：由 TLWEditor 的 01_SeedTables 生成，这里只读。
 * 行数对不上或关键卡被改坏，这条会红。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data_Assets, "ThreeLaneWager.Data.03_Assets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data_Assets::RunTest(const FString& Parameters)
{
	using namespace TLW;

	UDataTable* Cards = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Cards.DT_Cards"));
	UDataTable* Opponents = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Opponents.DT_Opponents"));
	if (!TestNotNull(TEXT("DT_Cards 存在"), Cards) || !TestNotNull(TEXT("DT_Opponents 存在"), Opponents))
	{
		return false;
	}

	TestTrue(TEXT("卡表有内容（>= 27 行）"), Cards->GetRowNames().Num() >= 27);
	TestEqual(TEXT("人格表 3 行"), Opponents->GetRowNames().Num(), 3);

	FCardLibraryDataTable Library;
	Library.Initialize(Cards, Opponents, TArray<FName>());
	TestEqual(TEXT("库装载张数与表行数一致"), Library.NumCards(), Cards->GetRowNames().Num());
	TestEqual(TEXT("库装载 3 个人格"), Library.NumOpponents(), 3);

	const FCardDefinition* Statue = Library.FindCard(TEXT("Statue"));
	if (TestNotNull(TEXT("石像查得到"), Statue))
	{
		TestEqual(TEXT("石像 3 费"), Statue->Cost, 3);
		TestEqual(TEXT("石像 1 攻"), Statue->Attack, 1);
		TestEqual(TEXT("石像 5 血（起始牌基线已压低）"), Statue->Health, 5);
		TestEqual(TEXT("石像护盾 2"), Statue->Shield, 2);
	}

	const FCardDefinition* Gambler = Library.FindCard(TEXT("Gambler"));
	if (TestNotNull(TEXT("赌棍查得到"), Gambler))
	{
		if (TestTrue(TEXT("赌棍带一条效果"), Gambler->Effects.Num() > 0))
		{
			TestTrue(TEXT("赌棍的触发是回合开始"), Gambler->Effects[0].Trigger == ETriggerKind::OwnerTurnStart);
			TestEqual(TEXT("赌棍每回合 +1 攻"), Gambler->Effects[0].Magnitude, 1);
		}
	}

	const FCardDefinition* Trap = Library.FindCard(TEXT("Trap"));
	if (TestNotNull(TEXT("陷阱查得到"), Trap))
	{
		TestTrue(TEXT("陷阱是法术"), Trap->Type == ECardType::Spell);
		TestTrue(TEXT("陷阱效果解析"), Trap->HasEffect(EEffectKind::DamageEnemyMinion));
		TestTrue(TEXT("陷阱目标解析"), Trap->GetRequiredTargetKind() == ETargetKind::EnemyMinion);
		if (TestTrue(TEXT("陷阱带效果"), Trap->Effects.Num() > 0))
		{
			TestEqual(TEXT("陷阱 3 点伤害"), Trap->Effects[0].Magnitude, 3);
		}
	}

	const FCardDefinition* Hound = Library.FindCard(TEXT("Hound"));
	if (TestNotNull(TEXT("猎犬查得到"), Hound))
	{
		TestTrue(TEXT("猎犬冲锋"), Hound->HasEffect(EEffectKind::GrantCharge));
	}

	// 前两场奖励 = 两张卡 + 一次删牌（数据表配置，代码里不该写死）
	{
		FOpponentProfile First;
		FOpponentProfile Second;
		if (TestTrue(TEXT("查得到第 1 场"), Library.FindOpponentProfile(TEXT("Accountant"), First)))
		{
			TestEqual(TEXT("第 1 场奖励 3 条"), First.Rewards.Num(), 3);
		}
		if (TestTrue(TEXT("查得到第 2 场"), Library.FindOpponentProfile(TEXT("Butcher"), Second)))
		{
			TestEqual(TEXT("第 2 场奖励 3 条"), Second.Rewards.Num(), 3);
			if (Second.Rewards.Num() == 3)
			{
				TestTrue(TEXT("第 2 场：加牌 / 加牌 / 删牌"),
					Second.Rewards[0].Kind == ERewardKind::AddCard
					&& Second.Rewards[1].Kind == ERewardKind::AddCard
					&& Second.Rewards[2].Kind == ERewardKind::RemoveCard);
			}
		}
	}

	FOpponentProfile Butcher;
	if (TestTrue(TEXT("屠夫查得到"), Library.FindOpponentProfile(TEXT("Butcher"), Butcher)))
	{
		TestEqual(TEXT("屠夫开秤 −1"), Butcher.OpeningScale, -1);
		TestEqual(TEXT("屠夫每回合 3 能量（偏强已削弱）"), Butcher.EnergyPerTurn, 3);
		TestTrue(TEXT("屠夫规则是镐头"), Butcher.Rule == EOpponentRule::Pickaxe);
		TestEqual(TEXT("屠夫牌组 12 张"), Butcher.DeckCardIds.Num(), 12);
		TestEqual(TEXT("屠夫侵略性 0.9"), Butcher.AiWeights.Aggression, 0.9f);
	}

	TArray<FName> Order;
	Library.GetOpponentOrder(Order);
	TestEqual(TEXT("顺序按 MatchOrder 推出 3 场"), Order.Num(), 3);
	if (Order.Num() == 3)
	{
		TestTrue(TEXT("第 1 场账房先生"), Order[0] == TEXT("Accountant"));
		TestTrue(TEXT("第 2 场屠夫"), Order[1] == TEXT("Butcher"));
		TestTrue(TEXT("第 3 场庄家"), Order[2] == TEXT("Dealer"));
	}

	// 奖励池 = 卡表里 bStarter == false 的卡（不再有独立奖励表）
	TArray<FName> Pool;
	Library.GetRewardPool(Pool);
	TestTrue(TEXT("奖励池至少 6 张"), Pool.Num() >= 6);

	TArray<FName> StarterCards;
	// 开局牌组来自 DA_StarterDeck（卡表不再提供），这里直接读资产验证
	const UTLWStarterDeckData* DeckAsset = LoadObject<UTLWStarterDeckData>(nullptr, TEXT("/Game/Data/DA_StarterDeck.DA_StarterDeck"));
	if (TestNotNull(TEXT("DA_StarterDeck 存在"), DeckAsset))
	{
		TestEqual(TEXT("初始牌组 10 张"), DeckAsset->CardIds.Num(), TLW::Rules::StarterDeckSize);

		// 初始牌不该出现在奖励池里
		int32 Overlap = 0;
		for (const FName& CardId : DeckAsset->CardIds)
		{
			Overlap += Pool.Contains(CardId) ? 1 : 0;
		}
		TestEqual(TEXT("初始牌不会出现在奖励池里"), Overlap, 0);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
