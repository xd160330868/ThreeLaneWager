#include "TLWRules/TLWMatchOutcome.h"

#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	bool FMatchOutcome::ApplyIfDecided(FCombatState& State)
	{
		if (State.GetResult() != EMatchResult::InProgress)
		{
			return true;
		}

		const EMatchResult Winner = State.GetScale().GetWinner();
		if (Winner == EMatchResult::InProgress)
		{
			return false;
		}

		State.SetResult(Winner);
		State.SetPhase(EMatchPhase::Finished);
		return true;
	}
}
