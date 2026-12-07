#pragma once

#include "CoreMinimal.h"

/**
 * 规则层全部硬性常数，唯一来源是 docs/00_玩法设计.md 第 3 / 5 / 8 节。
 * 规则层不许出现裸数字：一律引用这里。
 */
namespace TLW
{
	namespace Rules
	{
		// —— 牌桌（第 2 节：路）——
		inline constexpr int32 LaneCount = 3;

		// —— 刻度秤（第 3 节）——
		inline constexpr int32 ScaleMin = -10;
		inline constexpr int32 ScaleMax = 10;

		// —— 能量 / 手牌（第 3 节）——
		inline constexpr int32 PlayerMaxEnergy = 4;
		inline constexpr int32 PlayerOpeningHand = 4;
		inline constexpr int32 OpponentOpeningHand = 3;
		inline constexpr int32 DrawPerTurn = 1;
		inline constexpr int32 HandLimit = 6;

		// —— 牌组（第 3 节）——
		inline constexpr int32 StarterDeckSize = 12;
		inline constexpr int32 DeckSizeLimit = 16;

		// —— 轮回 / 灯（第 2、8 节）——
		inline constexpr int32 TotalMatches = 3;
		inline constexpr int32 StartingLamps = 3;

		// —— 战后奖励（第 5.3 节）——
		inline constexpr int32 RewardChoiceCount = 3;
		inline constexpr int32 RewardPickCount = 1;
	}
}
