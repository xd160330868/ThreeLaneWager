#include "TLWData/TLWCardLibraryDataTable.h"

#include "TLWCore/TLWRulesConstants.h"

#include "Engine/DataTable.h"
#include "TLWData/TLWCardTableRow.h"
#include "TLWData/TLWOpponentTableRow.h"
#include "TLWData/TLWRewardTableRow.h"

namespace TLW
{
	FCardLibraryDataTable::~FCardLibraryDataTable() = default;

	void FCardLibraryDataTable::Initialize(const UDataTable* InCardTable, const UDataTable* InOpponentTable, const UDataTable* InRewardTable, const TArray<FName>& InOpponentOrder)
	{
		Cards.Reset();
		CardIndexById.Reset();
		StarterDeckCardIds.Reset();
		Opponents.Reset();
		OpponentIndexById.Reset();
		RewardPoolCardIds.Reset();
		OpponentOrder = InOpponentOrder;

		if (InCardTable != nullptr)
		{
			static const FString Context(TEXT("FCardLibraryDataTable::Initialize(Cards)"));
			for (const FName& RowName : InCardTable->GetRowNames())
			{
				const FTLWCardTableRow* Row = InCardTable->FindRow<FTLWCardTableRow>(RowName, Context, false);
				if (Row == nullptr)
				{
					continue;
				}

				FCardDefinition Definition = Row->ToCardDefinition();
				if (Definition.Id.IsNone())
				{
					Definition.Id = RowName;   // 行名兜底，保证一定能按 ID 取到
				}

				if (Row->bStarter)
				{
					StarterDeckCardIds.Add(Definition.Id);
				}

				CardIndexById.Add(Definition.Id, Cards.Add(MoveTemp(Definition)));
			}
		}

		if (InOpponentTable != nullptr)
		{
			static const FString Context(TEXT("FCardLibraryDataTable::Initialize(Opponents)"));
			for (const FName& RowName : InOpponentTable->GetRowNames())
			{
				const FTLWOpponentTableRow* Row = InOpponentTable->FindRow<FTLWOpponentTableRow>(RowName, Context, false);
				if (Row == nullptr)
				{
					continue;
				}

				FOpponentProfile Profile = Row->ToOpponentProfile();
				if (Profile.Id.IsNone())
				{
					Profile.Id = RowName;
				}

				const int32 MatchOrder = Row->MatchOrder;
				OpponentIndexById.Add(Profile.Id, Opponents.Add(MoveTemp(Profile)));
				MatchOrderById.Add(Profile.Id, MatchOrder);
			}
		}

		if (OpponentOrder.Num() == 0 && Opponents.Num() > 0)
		{
			// 没有显式顺序：按 MatchOrder 升序，同序号再按 ID 定序，保证结果稳定
			TArray<TPair<int32, FName>> Ordered;
			for (const TPair<FName, int32>& Entry : MatchOrderById)
			{
				Ordered.Add(TPair<int32, FName>((Entry.Value > 0) ? Entry.Value : MAX_int32, Entry.Key));
			}
			Ordered.Sort([](const TPair<int32, FName>& A, const TPair<int32, FName>& B)
			{
				if (A.Key != B.Key)
				{
					return A.Key < B.Key;
				}
				return A.Value.LexicalLess(B.Value);
			});
			for (const TPair<int32, FName>& Entry : Ordered)
			{
				OpponentOrder.Add(Entry.Value);
			}
		}
		
		if (InRewardTable != nullptr)
		{
			static const FString Context(TEXT("FCardLibraryDataTable::Initialize(Rewards)"));
			for (const FName& RowName : InRewardTable->GetRowNames())
			{
				const FTLWRewardTableRow* Row = InRewardTable->FindRow<FTLWRewardTableRow>(RowName, Context, false);
				if (Row == nullptr)
				{
					continue;
				}
				RewardPoolCardIds.Add(Row->CardId.IsNone() ? RowName : Row->CardId);
			}
		}
	}

	const FCardDefinition* FCardLibraryDataTable::FindCard(FName CardId) const
	{
		const int32* Index = CardIndexById.Find(CardId);
		return (Index != nullptr && Cards.IsValidIndex(*Index)) ? &Cards[*Index] : nullptr;
	}

	bool FCardLibraryDataTable::FindOpponentProfile(FName ProfileId, FOpponentProfile& OutProfile) const
	{
		const int32* Index = OpponentIndexById.Find(ProfileId);
		if (Index == nullptr || !Opponents.IsValidIndex(*Index))
		{
			return false;
		}
		OutProfile = Opponents[*Index];
		return true;
	}

	void FCardLibraryDataTable::GetRewardPool(TArray<FName>& OutCardIds) const
	{
		OutCardIds = RewardPoolCardIds;
	}

	void FCardLibraryDataTable::GetOpponentOrder(TArray<FName>& OutProfileIds) const
	{
		OutProfileIds = OpponentOrder;
	}

	void FCardLibraryDataTable::GetStarterDeck(TArray<FName>& OutCardIds) const
	{
		OutCardIds.Reset();
		if (StarterDeckCardIds.Num() == 0)
		{
			return;
		}

		// 起始行按顺序循环铺满到 Rules::StarterDeckSize（当前 50 张，用于界面与牌库压力测试）
		for (int32 Index = 0; Index < Rules::StarterDeckSize; ++Index)
		{
			OutCardIds.Add(StarterDeckCardIds[Index % StarterDeckCardIds.Num()]);
		}
	}

	int32 FCardLibraryDataTable::NumCards() const { return Cards.Num(); }

	int32 FCardLibraryDataTable::NumOpponents() const { return Opponents.Num(); }
}