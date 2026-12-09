#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "GameplayTagContainer.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 数据驱动（第 5.1 节、第 13 节）：卡表按 Category 分两套字段，行 → 规则结构体的映射要一一对得上。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data_RowConversion, "ThreeLaneWager.Data.01_RowConversion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data_RowConversion::RunTest(const FString& Parameters)
{
	using namespace TLW;

	const FGameplayTag ChargeTag = FGameplayTag::RequestGameplayTag(TEXT("Card.Keyword.Charge"), false);
	if (!TestTrue(TEXT("Card.Keyword.Charge 标签存在"), ChargeTag.IsValid()))
	{
		return false;
	}

	// —— 随从行：只有随从字段进得了规则层 ——
	FTLWCardTableRow MinionRow;
	MinionRow.CardId = TEXT("Statue");
	MinionRow.DisplayName = TEXT("石像");
	MinionRow.Category = ETLWCardCategory::Minion;
	MinionRow.Cost = 3;
	MinionRow.Minion.Attack = 1;
	MinionRow.Minion.Health = 6;
	MinionRow.Minion.Shield = 2;
	MinionRow.RulesText = TEXT("护盾 2");

	const FCardDefinition Card = MinionRow.ToCardDefinition();
	TestTrue(TEXT("随从类型"), Card.Type == ECardType::Minion);
	TestEqual(TEXT("费用"), Card.Cost, 3);
	TestEqual(TEXT("攻击来自 Minion 结构体"), Card.Attack, 1);
	TestEqual(TEXT("生命来自 Minion 结构体"), Card.Health, 6);
	TestEqual(TEXT("护盾来自 Minion 结构体"), Card.Shield, 2);
	TestFalse(TEXT("没有配置冲锋效果就没有冲锋"), Card.HasEffect(EEffectKind::GrantCharge));
	TestEqual(TEXT("没有效果时 Effects 为空"), Card.Effects.Num(), 0);

	// 冲锋现在是一条效果：GrantCharge + SelfLane + 立即
	{
		FTLWCardEffect Charge;
		Charge.Kind = ETLWCardEffectKind::GrantCharge;
		Charge.TargetScope = ETLWEffectTargetScope::SelfLane;
		Charge.Trigger = ETLWCardTrigger::None;
		MinionRow.Effects.Add(Charge);
	}

	const FCardDefinition ChargingCard = MinionRow.ToCardDefinition();
	TestTrue(TEXT("配了 GrantCharge 效果即视为冲锋"), ChargingCard.HasEffect(EEffectKind::GrantCharge));
	TestEqual(TEXT("效果数组被带进定义"), ChargingCard.Effects.Num(), 1);

	// —— 赌棍：随从的场上被动只用 Trigger + Magnitude ——
	FTLWCardTableRow Gambler;
	Gambler.CardId = TEXT("Gambler");
	Gambler.Category = ETLWCardCategory::Minion;
	Gambler.Cost = 2;
	Gambler.Minion.Attack = 1;
	Gambler.Minion.Health = 3;
	{
		FTLWCardEffect Passive;
		Passive.Kind = ETLWCardEffectKind::BuffAttack;
		Passive.Magnitude = 1;
		Passive.TargetScope = ETLWEffectTargetScope::SelfLane;
		Passive.Trigger = ETLWCardTrigger::OwnerTurnStart;
		Gambler.Effects.Add(Passive);
	}
	const FCardDefinition GamblerCard = Gambler.ToCardDefinition();
	if (TestEqual(TEXT("随从被动解析为一条效果"), GamblerCard.Effects.Num(), 1))
	{
		TestTrue(TEXT("触发时机是回合开始"), GamblerCard.Effects[0].Trigger == ETriggerKind::OwnerTurnStart);
		TestTrue(TEXT("效果是加攻击"), GamblerCard.Effects[0].Kind == EEffectKind::BuffAttack);
		TestEqual(TEXT("被动数值来自 Magnitude"), GamblerCard.Effects[0].Magnitude, 1);
	}

	// —— 法术行：只有效果字段进规则层 ——
	FTLWCardTableRow SpellRow;
	SpellRow.CardId = TEXT("Trap");
	SpellRow.Category = ETLWCardCategory::Spell;
	SpellRow.Cost = 2;
	SpellRow.Minion.Attack = 9;   // 故意填脏：法术不该采信随从数值
	SpellRow.Minion.Health = 9;
	{
		FTLWCardEffect Damage;
		Damage.Kind = ETLWCardEffectKind::DamageEnemyMinion;
		Damage.Magnitude = 3;
		Damage.TargetScope = ETLWEffectTargetScope::ChosenEnemyMinion;
		SpellRow.Effects.Add(Damage);
	}

	const FCardDefinition SpellCard = SpellRow.ToCardDefinition();
	TestTrue(TEXT("法术类型"), SpellCard.Type == ECardType::Spell);
	if (TestEqual(TEXT("法术带来一条效果"), SpellCard.Effects.Num(), 1))
	{
		TestTrue(TEXT("效果种类映射"), SpellCard.Effects[0].Kind == EEffectKind::DamageEnemyMinion);
		TestEqual(TEXT("效果数值"), SpellCard.Effects[0].Magnitude, 3);
		TestTrue(TEXT("目标类型映射"), SpellCard.Effects[0].TargetKind == ETargetKind::EnemyMinion);
	}
	TestTrue(TEXT("需要玩家选的目标来自效果"), SpellCard.GetRequiredTargetKind() == ETargetKind::EnemyMinion);
	TestEqual(TEXT("法术不采信 Minion 攻击"), SpellCard.Attack, 0);
	TestEqual(TEXT("法术不采信 Minion 生命"), SpellCard.Health, 0);

	// —— 结构自洽性：随从不能要求玩家选目标，法术必须有实际效果 ——
	FString ValidationError;

	FTLWCardTableRow BadMinion;
	BadMinion.CardId = TEXT("BadMinion");
	BadMinion.Category = ETLWCardCategory::Minion;
	BadMinion.Cost = 1;
	BadMinion.Minion.Attack = 1;
	BadMinion.Minion.Health = 1;
	{
		FTLWCardEffect Bad;
		Bad.Kind = ETLWCardEffectKind::GrantShield;
		Bad.Magnitude = 2;
		Bad.TargetScope = ETLWEffectTargetScope::ChosenFriendlyMinion;
		BadMinion.Effects.Add(Bad);
	}
	TestFalse(TEXT("随从卡要求玩家选目标 → 校验不通过"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("错误信息点名随从"), ValidationError.Contains(TEXT("随从")));

	BadMinion.Effects[0].TargetScope = ETLWEffectTargetScope::RandomFriendlyMinion;
	TestTrue(TEXT("随从卡用自动随机范围 → 合法"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("随机目标映射到规则层"),
		BadMinion.ToCardDefinition().Effects[0].TargetKind == ETargetKind::RandomFriendlyMinion);

	BadMinion.Effects[0].TargetScope = ETLWEffectTargetScope::OpposingMinion;
	TestTrue(TEXT("对位目标合法"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("对位映射到规则层"),
		BadMinion.ToCardDefinition().Effects[0].TargetKind == ETargetKind::OpposingMinion);

	FTLWCardTableRow EmptySpell;
	EmptySpell.CardId = TEXT("EmptySpell");
	EmptySpell.Category = ETLWCardCategory::Spell;
	EmptySpell.Cost = 1;
	TestFalse(TEXT("法术卡没有效果 → 校验不通过"), EmptySpell.Validate(ValidationError));
	TestTrue(TEXT("错误信息点名法术"), ValidationError.Contains(TEXT("法术")));

	FTLWCardTableRow GoodSpell;
	GoodSpell.CardId = TEXT("GoodSpell");
	GoodSpell.Category = ETLWCardCategory::Spell;
	GoodSpell.Cost = 1;
	{
		FTLWCardEffect Good;
		Good.Kind = ETLWCardEffectKind::DamageEnemyMinion;
		Good.Magnitude = 3;
		Good.TargetScope = ETLWEffectTargetScope::ChosenEnemyMinion;
		GoodSpell.Effects.Add(Good);
	}
	TestTrue(TEXT("法术卡玩家选目标 → 合法"), GoodSpell.Validate(ValidationError));

	FTLWCardTableRow NoHealthMinion;
	NoHealthMinion.CardId = TEXT("NoHealth");
	NoHealthMinion.Category = ETLWCardCategory::Minion;
	NoHealthMinion.Cost = 1;
	NoHealthMinion.Minion.Attack = 1;
	NoHealthMinion.Minion.Health = 0;
	TestFalse(TEXT("随从没生命 → 校验不通过"), NoHealthMinion.Validate(ValidationError));

	// —— 人格行保持不变 ——
	FTLWOpponentTableRow OpponentRow;
	OpponentRow.ProfileId = TEXT("Butcher");
	OpponentRow.OpeningScale = -1;
	OpponentRow.EnergyPerTurn = 4;
	OpponentRow.RuleId = TEXT("Pickaxe");
	OpponentRow.DeckCardIds.Add(TEXT("Cleaver"));
	OpponentRow.Aggression = 0.9f;
	const FOpponentProfile Profile = OpponentRow.ToOpponentProfile();
	TestEqual(TEXT("开秤偏移"), Profile.OpeningScale, -1);
	TestTrue(TEXT("规则解析为镐头"), Profile.Rule == EOpponentRule::Pickaxe);
	TestEqual(TEXT("牌组张数"), Profile.DeckCardIds.Num(), 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
