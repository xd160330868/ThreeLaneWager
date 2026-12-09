#include "TLWTestCardLibrary.h"

namespace TLW
{
	namespace Test
	{
		const FCardDefinition* FInMemoryCardLibrary::FindCard(FName CardId) const
		{
			return Cards.Find(CardId);
		}

		bool FInMemoryCardLibrary::FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const
		{
			const FOpponentProfile* Found = OpponentProfiles.Find(ProfileId);
			if (Found == nullptr)
			{
				return false;
			}
			OutProfile = *Found;
			return true;
		}

		void FInMemoryCardLibrary::GetRewardPool(TArray<FName>& OutCardIds) const
		{
			OutCardIds = RewardPool;
		}

		void FInMemoryCardLibrary::GetOpponentOrder(TArray<FName>& OutProfileIds) const
		{
			OutProfileIds = OpponentOrder;
		}

		void FInMemoryCardLibrary::GetStarterDeck(TArray<FName>& OutCardIds) const
		{
			OutCardIds = StarterDeck;
		}

	}
}
