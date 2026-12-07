#include "TLWContent/TLWAiPolicy.h"
#include "TLWContent/TLWAiEvaluator.h"
#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	bool FAiPolicy::ChoosePlay(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, FPlayRequest& OutRequest)
	{
		// TODO(第 2 天)
		return false;
	}

	void FAiPolicy::PlanTurn(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, TArray<FPlayRequest>& OutPlays)
	{
		// TODO(第 2 天)
	}
}
