#include "Rules/Ai/TLWAiEvaluator.h"
#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	TArray<FAiCandidate> FAiEvaluator::EnumerateCandidates(const FCombatState& State, EFaction AiSide)
	{
		// TODO(第 2 天)
		return TArray<FAiCandidate>();
	}

	int32 FAiEvaluator::EstimateScalePushForPlay(const FCombatState& State, EFaction AiSide, const FPlayRequest& Request)
	{
		// TODO(第 2 天): 空路=全额；有牌=扣掉护盾与剩余生命后剩余部分
		return 0;
	}

	float FAiEvaluator::ScoreCandidate(const FAiCandidate& Candidate, const FAiWeights& Weights)
	{
		// TODO(第 2 天): 照第 7 节公式实现
		return 0.f;
	}
}
