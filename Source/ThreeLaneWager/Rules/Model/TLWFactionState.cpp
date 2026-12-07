#include "Rules/Model/TLWFactionState.h"

namespace TLW
{
	void FFactionState::Initialize(EFaction InSide, int32 InMaxEnergy, int32 Seed)
	{
		// TODO(第 1 天)
	}

	void FFactionState::BeginTurn()
	{
		// TODO(第 1 天)
	}

	bool FFactionState::CanAfford(int32 Cost) const { return false; }
	void FFactionState::SpendEnergy(int32 Amount) {}
	void FFactionState::Reset() {}
}
