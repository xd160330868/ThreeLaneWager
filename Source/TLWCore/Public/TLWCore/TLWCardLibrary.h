#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCore/TLWOpponentProfile.h"

namespace TLW
{
	/**
	 * 数据表访问的纯 C++ 抽象：规则层只通过它取卡牌 / 人格数据，
	 * 不直接碰 UDataTable（第 13 节：新增内容不改代码）。
	 */
	class TLWCORE_API FCardLibrary
	{
	public:
		/** 析构必须导出：跨模块 delete 派生对象要靠它（inline = default 不会导出 vtable） */
		virtual ~FCardLibrary();

		virtual const FCardDefinition* FindCard(FName CardId) const = 0;
		virtual bool FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const = 0;
		/** 战后奖励池（第 5.3 节，6 张） */
		virtual void GetRewardPool(TArray<FName>& OutCardIds) const = 0;

		/** 库自带的初始牌组；数据表实现返回空（开局牌组由 DA / 蓝图提供），测试库用它塞固定牌组 */
		virtual void GetStarterDeck(TArray<FName>& OutCardIds) const = 0;

		/** 三场的人格顺序（第 8 节：账房先生 → 屠夫 → 庄家），按场次下标取用 */
		virtual void GetOpponentOrder(TArray<FName>& OutProfileIds) const = 0;

		/** 玩家起始牌组（第 5.2 节 12 张），由数据决定而不是写死在代码里 */
	};

}
