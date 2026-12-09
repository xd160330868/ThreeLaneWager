#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWAiWeights.h"
#include "TLWCore/TLWRewardTypes.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	/**
	 * 一个人格（第 6 节）：牌组 + 专属规则 + AI 参数 + 开秤偏移 + 回合能量。
	 * 第 2 天由 FTLWOpponentTableRow 装配，规则层只认这个结构。
	 */
	struct FOpponentProfile
	{
		FName Id;
		FText DisplayName;

		/** 拟人化文案，必须在战斗界面常显（第 6 节末） */
		FText RulesText;

		int32 OpeningScale = 0;
		int32 EnergyPerTurn = 3;
		EOpponentRule Rule = EOpponentRule::None;

		/** 12 张牌组按 ID 记录，重复即多张 */
		TArray<FName> DeckCardIds;

		FAiWeights AiWeights;

		/** 打赢这个对手后给哪些奖励（顺序即界面按钮顺序）；空 = 用默认 两张卡 + 一次删牌 */
		TArray<FRewardGrant> Rewards;
	};
}
