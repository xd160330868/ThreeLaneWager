#include "TLWGame/TLWUiTargeting.h"

#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	namespace UI
	{
		namespace
		{
			int32 FirstEmptyLane(const FCombatState& State, EFaction Side)
			{
				for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
				{
					const ELane Lane = static_cast<ELane>(LaneIndex);
					if (!State.GetBoard().IsOccupied(Side, Lane))
					{
						return LaneIndex;
					}
				}
				return INDEX_NONE;
			}

			int32 FirstOccupiedLane(const FCombatState& State, EFaction Side)
			{
				for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
				{
					if (State.GetBoard().IsOccupied(Side, static_cast<ELane>(LaneIndex)))
					{
						return LaneIndex;
					}
				}
				return INDEX_NONE;
			}
		}

		int32 PickLaneForCard(const FCombatState& State, EFaction Side, const FCardInstance& Card)
		{
			const FCardDefinition& Definition = Card.Definition;

			if (Definition.Type == ECardType::Minion)
			{
				return FirstEmptyLane(State, Side);
			}

			switch (Definition.GetRequiredTargetKind())
			{
			case ETargetKind::EnemyMinion:
				return FirstOccupiedLane(State, OppositeFaction(Side));
			case ETargetKind::FriendlyMinion:
			{
				const int32 LaneIndex = FirstOccupiedLane(State, Side);
				return (LaneIndex != INDEX_NONE) ? LaneIndex : FirstEmptyLane(State, Side);
			}
			default:
			{
				const int32 LaneIndex = FirstEmptyLane(State, Side);
				return (LaneIndex != INDEX_NONE) ? LaneIndex : 0;
			}
			}
		}
	}
}
