#include "TLWRules/TLWAttackResolver.h"
#include "TLWRules/TLWOpponentRuleHooks.h"
#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	FAttackPhaseResult FAttackResolver::ResolveAttackPhase(FCombatState& State, EFaction AttackerSide, const IOpponentRuleHook* RuleHook)
	{
		// TODO(第 1 天): 按 CollectInAttackOrder 顺序逐路结算，遇胜负立即 break
		return FAttackPhaseResult();
	}
}
