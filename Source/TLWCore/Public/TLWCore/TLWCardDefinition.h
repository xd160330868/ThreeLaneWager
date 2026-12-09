#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	/** 一条可配置效果：种类 + 数值 + 目标范围 + 触发时机 */
	struct FCardEffect
	{
		EEffectKind Kind = EEffectKind::None;
		int32 Magnitude = 0;
		ETargetKind TargetKind = ETargetKind::None;
		ETriggerKind Trigger = ETriggerKind::None;
	};

	/**
	 * 一张卡的静态定义（第 5.1 节字段）。
	 * 第 2 天由 DataTable 行 FTLWCardTableRow 转换而来，规则层不直接读资产。
	 */
	struct FCardDefinition
	{
		FName Id;
		FText DisplayName;
		int32 Cost = 0;
		int32 Attack = 0;
		int32 Health = 0;
		ECardType Type = ECardType::Minion;

		/** 护盾 N（第 5.1 节），0 表示无护盾 */
		int32 Shield = 0;

		/** 一回合能攻击几次（默认 1；将来可用 GE 改成 2） */
		int32 AttacksPerTurn = 1;

		/**
		 * 这张卡的全部效果：一张卡可以配多条，各自带种类 / 数值 / 目标范围 / 触发时机。
		 * - Trigger == None：出牌时结算（法术的出牌效果、随从的入场效果）
		 * - Trigger == OwnerTurnStart / OwnerTurnEnd：挂在场上按回合触发
		 * - 需要玩家选目标的那一条，由 GetRequiredTargetKind() 指出
		 */
		TArray<FCardEffect> Effects;

		/** 是否带某个种类的效果 */
		bool HasEffect(EEffectKind Kind) const
		{
			for (const FCardEffect& Effect : Effects)
			{
				if (Effect.Kind == Kind)
				{
					return true;
				}
			}
			return false;
		}

		/** 找"需要玩家选目标"的那一条（没有就返回 nullptr） */
		const FCardEffect* FindChosenTargetEffect() const
		{
			for (const FCardEffect& Effect : Effects)
			{
				if (RequiresPlayerChoice(Effect.TargetKind))
				{
					return &Effect;
				}
			}
			return nullptr;
		}

		/** 出牌时需要玩家选的目标类型；不需要选就返回 None */
		ETargetKind GetRequiredTargetKind() const
		{
			const FCardEffect* Chosen = FindChosenTargetEffect();
			return Chosen != nullptr ? Chosen->TargetKind : ETargetKind::None;
		}

		/** 卡面效果说明（数据表里的一行文字） */
		FText RulesText;
	};
}
