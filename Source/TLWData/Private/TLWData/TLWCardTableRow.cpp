#include "TLWData/TLWCardTableRow.h"

#include "TLWData/TLWDataIds.h"

TLW::FCardDefinition FTLWCardTableRow::ToCardDefinition() const
{
	TLW::FCardDefinition Definition;
	Definition.Id = CardId;
	Definition.DisplayName = FText::FromString(DisplayName);
	Definition.Cost = Cost;
	Definition.Attack = Attack;
	Definition.Health = Health;
	Definition.Type = bSpell ? TLW::ECardType::Spell : TLW::ECardType::Minion;

	// 关键字（第 5.1 节）：冲锋、护盾 N
	Definition.bCharge = bCharge;
	Definition.Shield = Shield;

	// 出牌效果与场上触发都用 ID 字符串，转换集中在 TLWDataIds
	Definition.Effect = TLW::Data::ParseEffectKind(EffectId);
	Definition.EffectMagnitude = EffectMagnitude;
	Definition.TargetKind = TLW::Data::ParseTargetKind(TargetKindId);
	Definition.Trigger = TLW::Data::ParseTriggerKind(TriggerId);
	Definition.TriggerMagnitude = TriggerMagnitude;

	Definition.RulesText = FText::FromString(RulesText);
	return Definition;
}
