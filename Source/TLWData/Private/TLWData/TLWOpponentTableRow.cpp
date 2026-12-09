#include "TLWData/TLWOpponentTableRow.h"

namespace
{
	TLW::EOpponentRule ToCoreOpponentRule(FName RuleId)
	{
		if (RuleId == TEXT("Pickaxe"))
		{
			return TLW::EOpponentRule::Pickaxe;
		}
		if (RuleId == TEXT("Cut"))
		{
			return TLW::EOpponentRule::Cut;
		}
		return TLW::EOpponentRule::None;
	}
}

TLW::FOpponentProfile FTLWOpponentTableRow::ToOpponentProfile() const
{
	TLW::FOpponentProfile Profile;
	Profile.Id = ProfileId;
	Profile.DisplayName = FText::FromString(DisplayName);
	Profile.RulesText = FText::FromString(RulesText);
	Profile.OpeningScale = OpeningScale;
	Profile.EnergyPerTurn = EnergyPerTurn;
	Profile.Rule = ToCoreOpponentRule(RuleId);
	Profile.DeckCardIds = DeckCardIds;

	for (const FName& RewardName : RewardKinds)
	{
		TLW::ERewardKind Kind = TLW::ERewardKind::AddCard;
		if (TLW::ParseRewardKind(RewardName, Kind))
		{
			TLW::FRewardGrant Grant;
			Grant.Kind = Kind;
			Profile.Rewards.Add(Grant);
		}
	}

	Profile.AiWeights.Aggression = Aggression;
	Profile.AiWeights.EmptyLanePreference = EmptyLanePreference;
	Profile.AiWeights.BlockPreference = BlockPreference;
	return Profile;
}
