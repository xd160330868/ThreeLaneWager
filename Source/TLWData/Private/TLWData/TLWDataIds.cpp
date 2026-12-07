#include "TLWData/TLWDataIds.h"

namespace TLW
{
	namespace Data
	{
		EEffectKind ParseEffectKind(FName EffectId)
		{
			if (EffectId.IsNone()) { return EEffectKind::None; }
			if (EffectId == TEXT("BuffAttack")) { return EEffectKind::BuffAttack; }
			if (EffectId == TEXT("GrantShield")) { return EEffectKind::GrantShield; }
			if (EffectId == TEXT("DamageEnemyMinion")) { return EEffectKind::DamageEnemyMinion; }
			if (EffectId == TEXT("DrawCards")) { return EEffectKind::DrawCards; }
			UE_LOG(LogTemp, Warning, TEXT("未知的卡牌效果 ID：%s，按 None 处理"), *EffectId.ToString());
			return EEffectKind::None;
		}

		ETargetKind ParseTargetKind(FName TargetKindId)
		{
			if (TargetKindId.IsNone()) { return ETargetKind::None; }
			if (TargetKindId == TEXT("FriendlyMinion")) { return ETargetKind::FriendlyMinion; }
			if (TargetKindId == TEXT("EnemyMinion")) { return ETargetKind::EnemyMinion; }
			if (TargetKindId == TEXT("SelfLane")) { return ETargetKind::SelfLane; }
			if (TargetKindId == TEXT("AllFriendlyMinions")) { return ETargetKind::AllFriendlyMinions; }
			UE_LOG(LogTemp, Warning, TEXT("未知的目标类型 ID：%s，按 None 处理"), *TargetKindId.ToString());
			return ETargetKind::None;
		}

		ETriggerKind ParseTriggerKind(FName TriggerId)
		{
			if (TriggerId.IsNone()) { return ETriggerKind::None; }
			if (TriggerId == TEXT("OwnerTurnStart")) { return ETriggerKind::OwnerTurnStart; }
			UE_LOG(LogTemp, Warning, TEXT("未知的触发时机 ID：%s，按 None 处理"), *TriggerId.ToString());
			return ETriggerKind::None;
		}

		EOpponentRule ParseOpponentRule(FName RuleId)
		{
			if (RuleId.IsNone()) { return EOpponentRule::None; }
			if (RuleId == TEXT("Pickaxe")) { return EOpponentRule::Pickaxe; }
			if (RuleId == TEXT("Cut")) { return EOpponentRule::Cut; }
			UE_LOG(LogTemp, Warning, TEXT("未知的人格规则 ID：%s，按 None 处理"), *RuleId.ToString());
			return EOpponentRule::None;
		}

		const TCHAR* ToString(EEffectKind Kind)
		{
			switch (Kind)
			{
			case EEffectKind::BuffAttack: return TEXT("BuffAttack");
			case EEffectKind::GrantShield: return TEXT("GrantShield");
			case EEffectKind::DamageEnemyMinion: return TEXT("DamageEnemyMinion");
			case EEffectKind::DrawCards: return TEXT("DrawCards");
			default: return TEXT("None");
			}
		}

		const TCHAR* ToString(ETriggerKind Kind)
		{
			return (Kind == ETriggerKind::OwnerTurnStart) ? TEXT("OwnerTurnStart") : TEXT("None");
		}

		const TCHAR* ToString(EOpponentRule Rule)
		{
			switch (Rule)
			{
			case EOpponentRule::Pickaxe: return TEXT("Pickaxe");
			case EOpponentRule::Cut: return TEXT("Cut");
			default: return TEXT("None");
			}
		}
	}
}
