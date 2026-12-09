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
		inline constexpr int32 StarterDeckSize = 10;
		/** 牌组成长上限：与起始张数解耦，保留原来的 54（战后选牌不会再涨超过这个数） */
		inline constexpr int32 DeckSizeLimit = 54;

	/**
	 * 新的一轮种子：取自当前 UTC 时间（比毫秒更细，100ns 刻度），混散后取 31 位。
	 * 只影响「这一轮是哪一轮」；战斗内的一切仍然由 RoundSeed 确定性推导，读档可复现。
	 */
	inline int32 MakeTimeSeed()
	{
		const int64 Ticks = FDateTime::UtcNow().GetTicks();
		const int64 Mixed = Ticks ^ (Ticks >> 21) ^ (Ticks >> 42);
		return static_cast<int32>(Mixed & 0x7FFFFFFF) | 1;
	}

	/** 每场战斗种子的偏移步长：同一轮里三场不会抽到完全相同的手牌 */
	inline constexpr int32 MatchSeedStride = 977;

	/** 本场战斗的随机种子：读档必须用同一个值重开，抽牌堆才一致 */
	inline int32 MakeMatchSeed(int32 RunSeed, int32 MatchIndex)
	{
		return RunSeed + MatchIndex * MatchSeedStride;
	}

		// —— 轮回 / 灯（第 2、8 节）——
		inline constexpr int32 TotalMatches = 3;
		// 灯的容错设计已删除：输掉一场就是本轮结束（玩家可读档重打，灯没有意义）

		// —— 战后奖励（第 5.3 节）——
		inline constexpr int32 RewardChoiceCount = 3;
		inline constexpr int32 RewardPickCount = 1;
	}
}
