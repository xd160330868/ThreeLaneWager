#include "TLWData/TLWCardTableRow.h"

namespace
{
	const TCHAR* ChargeTagName = TEXT("Card.Keyword.Charge");

	TLW::EEffectKind ToCoreEffectKind(ETLWCardEffectKind Kind)
	{
	switch (Kind)
	{
	case ETLWCardEffectKind::BuffAttack:        return TLW::EEffectKind::BuffAttack;
	case ETLWCardEffectKind::GrantShield:       return TLW::EEffectKind::GrantShield;
	case ETLWCardEffectKind::DamageEnemyMinion: return TLW::EEffectKind::DamageEnemyMinion;
	case ETLWCardEffectKind::DrawCards:         return TLW::EEffectKind::DrawCards;
	default:                                    return TLW::EEffectKind::None;
	}
	}

	TLW::ETargetKind ToCoreTargetKind(ETLWEffectTargetScope Scope)
	{
	switch (Scope)
	{
	case ETLWEffectTargetScope::ChosenFriendlyMinion: return TLW::ETargetKind::FriendlyMinion;
	case ETLWEffectTargetScope::ChosenEnemyMinion:    return TLW::ETargetKind::EnemyMinion;
	case ETLWEffectTargetScope::SelfLane:             return TLW::ETargetKind::SelfLane;
	case ETLWEffectTargetScope::OpposingMinion:       return TLW::ETargetKind::OpposingMinion;
	case ETLWEffectTargetScope::AllFriendlyMinions:   return TLW::ETargetKind::AllFriendlyMinions;
	case ETLWEffectTargetScope::AllEnemyMinions:      return TLW::ETargetKind::AllEnemyMinions;
	case ETLWEffectTargetScope::RandomFriendlyMinion: return TLW::ETargetKind::RandomFriendlyMinion;
	case ETLWEffectTargetScope::RandomEnemyMinion:    return TLW::ETargetKind::RandomEnemyMinion;
	default:                                          return TLW::ETargetKind::None;
	}
	}

	TLW::ETriggerKind ToCoreTriggerKind(ETLWCardTrigger Trigger)
	{
	return (Trigger == ETLWCardTrigger::OwnerTurnStart) ? TLW::ETriggerKind::OwnerTurnStart : TLW::ETriggerKind::None;
	}
}

bool FTLWCardTableRow::HasCharge() const
{
	return Keywords.HasTagExact(FGameplayTag::RequestGameplayTag(ChargeTagName, false));
}

bool FTLWCardTableRow::Validate(FString& OutError) const
{
	OutError.Reset();

	if (CardId.IsNone())
	{
		OutError = TEXT("CardId 为空");
		return false;
	}

	if (Cost < 0)
	{
		OutError = FString::Printf(TEXT("%s：费用为负"), *CardId.ToString());
		return false;
	}

	if (IsMinion())
	{
		if (Minion.Attack < 0 || Minion.Health <= 0 || Minion.Shield < 0)
		{
			OutError = FString::Printf(TEXT("%s：随从的攻/血/盾不合法"), *CardId.ToString());
			return false;
		}

		// 随从出场时玩家没有选目标的机会：效果必须自带自动范围
		if (RequiresPlayerChoice(Effect.TargetScope))
		{
			OutError = FString::Printf(TEXT("%s：随从卡的效果不能要求玩家选目标"), *CardId.ToString());
			return false;
		}

		return true;
	}

	if (IsSpell())
	{
		if (Effect.IsEmpty())
		{
			OutError = FString::Printf(TEXT("%s：法术卡没有任何效果"), *CardId.ToString());
			return false;
		}
		if (Effect.Kind == ETLWCardEffectKind::None)
		{
			OutError = FString::Printf(TEXT("%s：法术卡的效果种类为空"), *CardId.ToString());
			return false;
		}
		return true;
	}

	OutError = FString::Printf(TEXT("%s：未知的卡类别"), *CardId.ToString());
	return false;
}

TLW::FCardDefinition FTLWCardTableRow::ToCardDefinition() const
{
	TLW::FCardDefinition Definition;
	Definition.Id = CardId;
	Definition.DisplayName = FText::FromString(DisplayName);
	Definition.Cost = Cost;
	Definition.RulesText = FText::FromString(RulesText);
	Definition.Type = IsSpell() ? TLW::ECardType::Spell : TLW::ECardType::Minion;

	// 战斗属性只有随从卡才有
	if (IsMinion())
	{
		Definition.Attack = Minion.Attack;
		Definition.Health = Minion.Health;
		Definition.Shield = Minion.Shield;
		Definition.bCharge = HasCharge();
	}

	// 效果字段两类卡共用
	Definition.Effect = ToCoreEffectKind(Effect.Kind);
	Definition.EffectMagnitude = Effect.Magnitude;
	Definition.TargetKind = ToCoreTargetKind(Effect.TargetScope);
	Definition.Trigger = ToCoreTriggerKind(Effect.Trigger);
	Definition.TriggerMagnitude = (Effect.Trigger != ETLWCardTrigger::None) ? Effect.Magnitude : 0;

	return Definition;
}
