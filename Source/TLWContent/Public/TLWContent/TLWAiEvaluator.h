#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWAiCandidate.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;

	/**
	 * AI 评分（第 7 节）：
	 * score = 预计推动的刻度 × 侵略性 + 预计抵消 × 阻挡偏好
	 *       + (空路 ? 1 : 0) × 空路偏好 × 2 − 费用浪费 × 0.5
	 */
	class TLWCONTENT_API FAiEvaluator
	{
	public:
		/** 枚举全部合法出牌（手牌 × 目标路） */
		static TArray<FAiCandidate> EnumerateCandidates(const FCombatState& State, EFaction AiSide);

		/** 按当前局面推算某路一次攻击实际能推动多少刻度 */
		static int32 EstimateScalePushForPlay(const FCombatState& State, EFaction AiSide, const FPlayRequest& Request);

		static float ScoreCandidate(const FAiCandidate& Candidate, const FAiWeights& Weights);
	};
}
