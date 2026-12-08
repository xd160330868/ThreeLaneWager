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
		inline constexpr int32 HandLimit = 10;

		// —— 牌组（第 3 节）——
		inline constexpr int32 StarterDeckSize = 50;
		inline constexpr int32 DeckSizeLimit = StarterDeckSize + 4; // 设计关系：起始 + 4 张成长（12→16；当前 50→54）

	/** 每场战斗种子的偏移步长：同一轮里三场不会抽到完全相同的手牌 */
	inline constexpr int32 MatchSeedStride = 977;

	/** 本场战斗的随机种子：读档必须用同一个值重开，抽牌堆才一致 */
	inline int32 MakeMatchSeed(int32 RunSeed, int32 MatchIndex)
	{
		return RunSeed + MatchIndex * MatchSeedStride;
	}

		// —— 轮回 / 灯（第 2、8 节）——
		inline constexpr int32 TotalMatches = 3;
		inline constexpr int32 StartingLamps = 3;

		// —— 战后奖励（第 5.3 节）——
		inline constexpr int32 RewardChoiceCount = 3;
		inline constexpr int32 RewardPickCount = 1;
	}
}
