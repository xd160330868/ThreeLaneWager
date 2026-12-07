#pragma once

#include "CoreMinimal.h"
#include "Rules/Ai/TLWAiWeights.h"
#include "Rules/Framework/TLWRulesTypes.h"

namespace TLW
{
	/** 一个「手牌 × 目标路」的候选出牌及其评分输入（第 7 节公式）。 */
	struct FAiCandidate
	{
		FPlayRequest Request;

		int32 EstimatedScalePush = 0;    // 预计推动的刻度
		int32 EstimatedBlockedPush = 0;  // 预计抵消的敌方下回合刻度推动量
		bool bTargetsEmptyLane = false;  // 该路原本为空
		int32 WastedEnergy = 0;          // 费用浪费

		float Score = 0.f;
	};
}
