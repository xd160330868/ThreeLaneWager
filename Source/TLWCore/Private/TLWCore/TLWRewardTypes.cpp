#include "TLWCore/TLWRewardTypes.h"

namespace TLW
{
	bool ParseRewardKind(const FName& InName, ERewardKind& OutKind)
	{
		const FString Text = InName.ToString();
		if (Text.Equals(TEXT("AddCard"), ESearchCase::IgnoreCase))
		{
			OutKind = ERewardKind::AddCard;
			return true;
		}
		if (Text.Equals(TEXT("RemoveCard"), ESearchCase::IgnoreCase))
		{
			OutKind = ERewardKind::RemoveCard;
			return true;
		}
		return false;
	}

	const TCHAR* RewardKindToString(ERewardKind Kind)
	{
		return Kind == ERewardKind::RemoveCard ? TEXT("RemoveCard") : TEXT("AddCard");
	}
}
