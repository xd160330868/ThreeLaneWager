#include "TLWData/TLWOpponentTableRow.h"

#include "TLWData/TLWDataIds.h"

TLW::FOpponentProfile FTLWOpponentTableRow::ToOpponentProfile() const
{
	TLW::FOpponentProfile Profile;
	Profile.Id = ProfileId;
	Profile.DisplayName = FText::FromString(DisplayName);
	Profile.RulesText = FText::FromString(RulesText);
	Profile.OpeningScale = OpeningScale;
	Profile.EnergyPerTurn = EnergyPerTurn;
	Profile.Rule = TLW::Data::ParseOpponentRule(RuleId);
	Profile.DeckCardIds = DeckCardIds;

	Profile.AiWeights.Aggression = Aggression;
	Profile.AiWeights.EmptyLanePreference = EmptyLanePreference;
	Profile.AiWeights.BlockPreference = BlockPreference;
	return Profile;
}
