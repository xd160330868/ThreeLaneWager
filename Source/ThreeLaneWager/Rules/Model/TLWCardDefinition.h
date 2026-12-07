#pragma once

#include "CoreMinimal.h"
#include "Rules/Framework/TLWRulesTypes.h"

namespace TLW
{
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

		/** 关键字：冲锋（第 5.1 节） */
		bool bCharge = false;
		/** 关键字：护盾 N（第 5.1 节），0 表示无护盾 */
		int32 Shield = 0;

		/** 出牌时的一次性效果（法术） */
		EEffectKind Effect = EEffectKind::None;
		int32 EffectMagnitude = 0;
		ETargetKind TargetKind = ETargetKind::None;

		/** 挂在场上的被动触发（第 5.2 节赌棍），每一轮己方回合开始结算一次 */
		ETriggerKind Trigger = ETriggerKind::None;
		int32 TriggerMagnitude = 0;

		/** 卡面效果说明（数据表里的一行文字） */
		FText RulesText;
	};
}
