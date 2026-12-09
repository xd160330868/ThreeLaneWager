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
	TestFalse(TEXT("没有冲锋标签就没有冲锋"), Card.bCharge);
	TestTrue(TEXT("无法术效果"), Card.Effect == EEffectKind::None);

	MinionRow.Keywords.AddTag(ChargeTag);
	TestTrue(TEXT("加冲锋标签后即冲锋"), MinionRow.ToCardDefinition().bCharge);
	TestTrue(TEXT("冲锋来自关键字标签"), MinionRow.ToCardDefinition().bCharge);

	// 随从卡即使填了攻血盾之外的字段，也不该带出法术效果
	MinionRow.Effect.Kind = ETLWCardEffectKind::DrawCards;
	MinionRow.Effect.Magnitude = 2;
	TestTrue(TEXT("随从的 Kind 不落成出牌效果以外的东西"), MinionRow.ToCardDefinition().Effect == EEffectKind::DrawCards);

	// —— 赌棍：随从的场上被动只用 Trigger + Magnitude ——
	FTLWCardTableRow Gambler;
	Gambler.CardId = TEXT("Gambler");
	Gambler.Category = ETLWCardCategory::Minion;
	Gambler.Cost = 2;
	Gambler.Minion.Attack = 1;
	Gambler.Minion.Health = 3;
	Gambler.Effect.Trigger = ETLWCardTrigger::OwnerTurnStart;
	Gambler.Effect.Magnitude = 1;
	const FCardDefinition GamblerCard = Gambler.ToCardDefinition();
	TestTrue(TEXT("随从被动解析为回合开始触发"), GamblerCard.Trigger == ETriggerKind::OwnerTurnStart);
	TestEqual(TEXT("被动数值来自 Magnitude"), GamblerCard.TriggerMagnitude, 1);
	TestTrue(TEXT("被动不是出牌效果"), GamblerCard.Effect == EEffectKind::None);

	// —— 法术行：只有效果字段进规则层 ——
	FTLWCardTableRow SpellRow;
	SpellRow.CardId = TEXT("Trap");
	SpellRow.Category = ETLWCardCategory::Spell;
	SpellRow.Cost = 2;
	SpellRow.Minion.Attack = 9;   // 故意填脏：法术不该采信随从数值
	SpellRow.Minion.Health = 9;
	SpellRow.Effect.Kind = ETLWCardEffectKind::DamageEnemyMinion;
	SpellRow.Effect.Magnitude = 3;
	SpellRow.Effect.TargetScope = ETLWEffectTargetScope::ChosenEnemyMinion;

	const FCardDefinition SpellCard = SpellRow.ToCardDefinition();
	TestTrue(TEXT("法术类型"), SpellCard.Type == ECardType::Spell);
	TestTrue(TEXT("效果种类映射"), SpellCard.Effect == EEffectKind::DamageEnemyMinion);
	TestTrue(TEXT("目标类型映射"), SpellCard.TargetKind == ETargetKind::EnemyMinion);
	TestEqual(TEXT("效果数值"), SpellCard.EffectMagnitude, 3);
	TestEqual(TEXT("法术不采信 Minion 攻击"), SpellCard.Attack, 0);
	TestEqual(TEXT("法术不采信 Minion 生命"), SpellCard.Health, 0);
	TestTrue(TEXT("法术没有回合开始触发"), SpellCard.Trigger == ETriggerKind::None);

	// —— 结构自洽性：随从不能要求玩家选目标，法术必须有实际效果 ——
	FString ValidationError;

	FTLWCardTableRow BadMinion;
	BadMinion.CardId = TEXT("BadMinion");
	BadMinion.Category = ETLWCardCategory::Minion;
	BadMinion.Cost = 1;
	BadMinion.Minion.Attack = 1;
	BadMinion.Minion.Health = 1;
	BadMinion.Effect.Kind = ETLWCardEffectKind::GrantShield;
	BadMinion.Effect.Magnitude = 2;
	BadMinion.Effect.TargetScope = ETLWEffectTargetScope::ChosenFriendlyMinion;
	TestFalse(TEXT("随从卡要求玩家选目标 → 校验不通过"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("错误信息点名随从"), ValidationError.Contains(TEXT("随从")));

	BadMinion.Effect.TargetScope = ETLWEffectTargetScope::RandomFriendlyMinion;
	TestTrue(TEXT("随从卡用自动随机范围 → 合法"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("随机目标映射到规则层"), BadMinion.ToCardDefinition().TargetKind == ETargetKind::RandomFriendlyMinion);

	BadMinion.Effect.TargetScope = ETLWEffectTargetScope::OpposingMinion;
	TestTrue(TEXT("对位目标合法"), BadMinion.Validate(ValidationError));
	TestTrue(TEXT("对位映射到规则层"), BadMinion.ToCardDefinition().TargetKind == ETargetKind::OpposingMinion);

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
	GoodSpell.Effect.Kind = ETLWCardEffectKind::DamageEnemyMinion;
	GoodSpell.Effect.Magnitude = 3;
	GoodSpell.Effect.TargetScope = ETLWEffectTargetScope::ChosenEnemyMinion;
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
