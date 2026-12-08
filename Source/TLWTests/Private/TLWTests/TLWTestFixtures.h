#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCore/TLWCardStats.h"

/**
 * 固定局面的测试夹具：所有验收测试都从这里取「标准牌桌」，避免每个用例各自搓状态。
 * 第 1 天实现（验收标准 1–6 共用）。
 */
namespace TLW
{
	class FCombatState;

	namespace Test
	{
		/** 一张卡的最小定义：只填断言要用的字段，其余取默认 */
		FCardDefinition MakeCard(FName Id, int32 Cost, int32 Attack, int32 Health, bool bCharge = false, int32 Shield = 0);

		/**
		 * 直接摆一张牌到指定方 / 指定路（绕过出牌流程，用于构造局面）。
		 * bReadyToAttack 默认 true：结算测试摆出来的牌不该带召唤失调。
		 */
		void PlaceCard(FCombatState& State, EFaction Side, ELane Lane, const FCardDefinition& Definition, TLW::IMatchValueFactory* StatsFactory = nullptr, bool bReadyToAttack = true);
	}
}
