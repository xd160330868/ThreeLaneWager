#include "Rules/Engine/TLWMatch.h"
#include "Rules/Data/TLWCardLibrary.h"
#include "Rules/Engine/TLWOpponentRuleHooks.h"
#include "Rules/Opponent/TLWOpponentProfile.h"

namespace TLW
{
	FMatch::FMatch() : Engine(State, nullptr) {}

	FMatch::~FMatch() = default;

	bool FMatch::Setup(const FOpponentProfile& Profile, const FCardLibrary& InLibrary, const TArray<FName>& PlayerDeckCardIds, int32 Seed)
	{
		// TODO(第 1 天): 建立牌组、装配 RuleHook、InitializeMatch(Profile.OpeningScale, ...)
		return false;
	}

	FCombatState& FMatch::GetState() { return State; }
	const FCombatState& FMatch::GetState() const { return State; }
	FTurnEngine& FMatch::GetTurnEngine() { return Engine; }
	EMatchResult FMatch::GetResult() const { return State.GetResult(); }
	bool FMatch::IsFinished() const { return State.GetResult() != EMatchResult::InProgress; }
}
