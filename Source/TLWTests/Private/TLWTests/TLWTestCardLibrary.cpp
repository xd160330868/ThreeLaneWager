#include "TLWTests/TLWTestCardLibrary.h"

namespace TLW
{
	namespace Test
	{
		const FCardDefinition* FInMemoryCardLibrary::FindCard(FName CardId) const
		{
			// TODO(第 1 天)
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
}
