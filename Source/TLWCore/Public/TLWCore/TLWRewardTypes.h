#pragma once

#include "CoreMinimal.h"

namespace TLW
{
	/** 战后奖励的种类：加一张牌 / 删一张牌（以后可加"升级一张牌"等） */
	enum class ERewardKind : uint8
	{
		AddCard,
		RemoveCard,
	};

	/** 一条奖励 = 一个按钮；数量即数组里出现几次 */
	struct FRewardGrant
	{
		ERewardKind Kind = ERewardKind::AddCard;
	};

	/** 数据表里写字符串：AddCard / RemoveCard（大小写不敏感，未知值忽略） */
	TLWCORE_API bool ParseRewardKind(const FName& InName, ERewardKind& OutKind);
	TLWCORE_API const TCHAR* RewardKindToString(ERewardKind Kind);
}
