#include "Rules/Data/TLWCardLibrary.h"

namespace TLW
{
	const FCardDefinition* FInMemoryCardLibrary::FindCard(FName CardId) const
	{
		// TODO(第 2 天): Cards.Find(CardId)
		return nullptr;
	}

	bool FInMemoryCardLibrary::FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const
	{
		// TODO(第 2 天)
		return false;
	}

	void FInMemoryCardLibrary::GetRewardPool(TArray<FName>& OutCardIds) const
	{
		// TODO(第 2 天)
	}

	void FInMemoryCardLibrary::GetOpponentOrder(TArray<FName>& OutProfileIds) const
	{
		// TODO(第 2 天)
	}
}
