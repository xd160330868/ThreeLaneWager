#include "Rules/Engine/TLWPlayValidator.h"
#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	EPlayRejection FPlayValidator::Validate(const FCombatState& State, EFaction Side, const FPlayRequest& Request)
	{
		// TODO(第 1 天)
		return EPlayRejection::None;
	}

	bool FPlayValidator::IsLegal(const FCombatState& State, EFaction Side, const FPlayRequest& Request)
	{
		return Validate(State, Side, Request) == EPlayRejection::None;
	}
}
