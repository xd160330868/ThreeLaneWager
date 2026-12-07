#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 数据驱动（第 5.1、6 节、第 13 节）：数据表行 → 规则结构体，未知 ID 落到 None 而不是崩。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Data_RowConversion, "ThreeLaneWager.Data.01_RowConversion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Data_RowConversion::RunTest(const FString& Parameters)
{
	using namespace TLW;

	FTLWCardTableRow Row;
	Row.CardId = TEXT("Stone");
	Row.DisplayName = TEXT("石像");
	Row.Cost = 3;
	Row.Attack = 1;
	Row.Health = 6;
	Row.bSpell = false;
	Row.bCharge = false;
	Row.Shield = 2;
	Row.EffectId = TEXT("None");
	Row.TargetKindId = TEXT("None");
	Row.TriggerId = TEXT("OwnerTurnStart");
	Row.TriggerMagnitude = 1;
	Row.RulesText = TEXT("护盾 2；每个己方回合开始攻击 +1");

	const FCardDefinition Card = Row.ToCardDefinition();
	TestTrue(TEXT("ID 保留"), Card.Id == TEXT("Stone"));
	TestEqual(TEXT("费用"), Card.Cost, 3);
	TestEqual(TEXT("攻击"), Card.Attack, 1);
	TestEqual(TEXT("生命"), Card.Health, 6);
	TestTrue(TEXT("生物"), Card.Type == ECardType::Minion);
	TestEqual(TEXT("护盾 2"), Card.Shield, 2);
	TestFalse(TEXT("非冲锋"), Card.bCharge);
	TestTrue(TEXT("被动触发解析为 OwnerTurnStart"), Card.Trigger == ETriggerKind::OwnerTurnStart);
	TestEqual(TEXT("触发数值"), Card.TriggerMagnitude, 1);
	TestTrue(TEXT("空效果 ID → None"), Card.Effect == EEffectKind::None);

	FTLWCardTableRow Spell;
	Spell.CardId = TEXT("Bolt");
	Spell.Cost = 2;
	Spell.bSpell = true;
	Spell.EffectId = TEXT("DamageEnemyMinion");
	Spell.EffectMagnitude = 3;
	Spell.TargetKindId = TEXT("EnemyMinion");
	const FCardDefinition SpellCard = Spell.ToCardDefinition();
	TestTrue(TEXT("法术"), SpellCard.Type == ECardType::Spell);
	TestTrue(TEXT("效果解析"), SpellCard.Effect == EEffectKind::DamageEnemyMinion);
	TestTrue(TEXT("目标解析"), SpellCard.TargetKind == ETargetKind::EnemyMinion);
	TestEqual(TEXT("效果数值"), SpellCard.EffectMagnitude, 3);

	FTLWCardTableRow Weird;
	Weird.CardId = TEXT("Weird");
	Weird.EffectId = TEXT("NotARealEffect");
	Weird.TargetKindId = TEXT("NotATarget");
	Weird.TriggerId = TEXT("NotATrigger");
	AddExpectedMessage(TEXT("未知的卡牌效果 ID"), ELogVerbosity::Warning);
	AddExpectedMessage(TEXT("未知的目标类型 ID"), ELogVerbosity::Warning);
	AddExpectedMessage(TEXT("未知的触发时机 ID"), ELogVerbosity::Warning);
	const FCardDefinition WeirdCard = Weird.ToCardDefinition();
	TestTrue(TEXT("未知效果不崩，落 None"), WeirdCard.Effect == EEffectKind::None);
	TestTrue(TEXT("未知目标落 None"), WeirdCard.TargetKind == ETargetKind::None);
	TestTrue(TEXT("未知触发落 None"), WeirdCard.Trigger == ETriggerKind::None);

	FTLWOpponentTableRow OpponentRow;
	OpponentRow.ProfileId = TEXT("Butcher");
	OpponentRow.DisplayName = TEXT("屠夫");
	OpponentRow.OpeningScale = -1;
	OpponentRow.EnergyPerTurn = 4;
	OpponentRow.RuleId = TEXT("Pickaxe");
	OpponentRow.DeckCardIds.Add(TEXT("Cleaver"));
	OpponentRow.Aggression = 0.9f;
	OpponentRow.EmptyLanePreference = 0.9f;
	OpponentRow.BlockPreference = 0.2f;

	const FOpponentProfile Profile = OpponentRow.ToOpponentProfile();
	TestTrue(TEXT("人格 ID"), Profile.Id == TEXT("Butcher"));
	TestEqual(TEXT("开秤偏移"), Profile.OpeningScale, -1);
	TestEqual(TEXT("每回合能量"), Profile.EnergyPerTurn, 4);
	TestTrue(TEXT("规则解析为镐头"), Profile.Rule == EOpponentRule::Pickaxe);
	TestEqual(TEXT("牌组张数"), Profile.DeckCardIds.Num(), 1);
	TestEqual(TEXT("侵略性"), Profile.AiWeights.Aggression, 0.9f);
	TestEqual(TEXT("阻挡偏好"), Profile.AiWeights.BlockPreference, 0.2f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS