#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	namespace Data
	{
		/**
		 * 数据表里的效果 / 目标 / 触发 / 人格规则都用 ID 字符串表达（新增同类卡只加一行，不改代码）。
		 * 这里是 ID → 枚举的唯一转换点；未知 ID 一律落到 None，不崩溃、不静默猜。
		 */
		TLWDATA_API EEffectKind ParseEffectKind(FName EffectId);
		TLWDATA_API ETargetKind ParseTargetKind(FName TargetKindId);
		TLWDATA_API ETriggerKind ParseTriggerKind(FName TriggerId);
		TLWDATA_API EOpponentRule ParseOpponentRule(FName RuleId);
		TLWDATA_API const TCHAR* ToString(EEffectKind Kind);
		TLWDATA_API const TCHAR* ToString(ETriggerKind Kind);
		TLWDATA_API const TCHAR* ToString(EOpponentRule Rule);
	}
}
