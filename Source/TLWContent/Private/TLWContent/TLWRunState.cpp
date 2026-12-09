#include "TLWContent/TLWRunState.h"

#include "Math/RandomStream.h"

#include "TLWCore/TLWRulesConstants.h"

namespace TLW
{
	void FRunState::StartNewRun(int32 InSeed, const TArray<FName>& StarterDeckCardIds)
	{
		Seed = InSeed;
		MatchIndex = 0;
		LampsRemaining = Rules::StartingLamps;
		TotalTurns = 0;
		ElapsedSeconds = 0.0;
		bCleared = false;

		PlayerDeck = StarterDeckCardIds;
		TakenRewards.Reset();
		PendingRewards.Reset();
		PendingRewardsUsed.Reset();
		AddRewardOffers.Reset();
	}

	int32 FRunState::GetSeed() const { return Seed; }
	int32 FRunState::GetMatchIndex() const { return MatchIndex; }
	int32 FRunState::GetLampsRemaining() const { return LampsRemaining; }
	bool FRunState::IsRunOver() const { return LampsRemaining <= 0; }
	bool FRunState::IsRunCleared() const { return bCleared; }
	int32 FRunState::GetTotalTurns() const { return TotalTurns; }
	double FRunState::GetElapsedSeconds() const { return ElapsedSeconds; }

	const TArray<FName>& FRunState::GetPlayerDeck() const { return PlayerDeck; }
	const TArray<FName>& FRunState::GetTakenRewards() const { return TakenRewards; }

	bool FRunState::RegisterMatchWin()
	{
		++MatchIndex;
		if (MatchIndex >= Rules::TotalMatches)
		{
			bCleared = true;
			return false;
		}
		return true;
	}

	bool FRunState::RegisterMatchLoss()
	{
		LampsRemaining = FMath::Max(0, LampsRemaining - 1);
		return IsRunOver();
	}

	void FRunState::AddTurns(int32 Turns) { TotalTurns += Turns; }

	void FRunState::AddElapsedSeconds(double Seconds) { ElapsedSeconds += Seconds; }

	void FRunState::AddRewardCard(FName CardId)
	{
		if (PlayerDeck.Num() >= Rules::DeckSizeLimit)
		{
			return;
		}

		PlayerDeck.Add(CardId);
		TakenRewards.Add(CardId);
	}

	// —————————————————— 战后奖励 ——————————————————

	void FRunState::GrantPostMatchRewards(const TArray<FRewardGrant>& Grants, const TArray<FName>& RewardPool, int32 InSeed)
	{
		// 1) 奖励条目：来自对手配置；没配就用默认（两张卡 + 一次删牌）
		PendingRewards.Reset();
		if (Grants.Num() > 0)
		{
			for (const FRewardGrant& Grant : Grants)
			{
				PendingRewards.Add(Grant.Kind);
			}
		}
		else
		{
			for (int32 Index = 0; Index < DefaultAddRewardCount(); ++Index)
			{
				PendingRewards.Add(ERewardKind::AddCard);
			}
			PendingRewards.Add(ERewardKind::RemoveCard);
		}
		PendingRewardsUsed.Init(false, PendingRewards.Num());

		// 2) 每一次三选一都独立：各自从卡全集里抽 RewardChoiceCount 张，且这一组内不重复。
		//    不存在「总奖励池」被前面的奖励抽空的说法，两次奖励拿到相同的牌也是允许的。
		AddRewardOffers.Reset();

		int32 OfferIndex = 0;
		for (const ERewardKind& Kind : PendingRewards)
		{
			if (Kind != ERewardKind::AddCard)
			{
				continue;
			}

			TArray<FName> Pool = RewardPool;
			// 每个奖励用自己的种子：同一存档读档后仍然一致，但不同奖励之间互不影响
			FRandomStream Stream(InSeed + OfferIndex * 7919);
			for (int32 Index = Pool.Num() - 1; Index > 0; --Index)
			{
				Pool.Swap(Index, Stream.RandRange(0, Index));
			}

			// 取前 RewardChoiceCount 张：洗牌保证互不相同
			for (int32 Choice = 0; Choice < RewardChoiceCount; ++Choice)
			{
				AddRewardOffers.Add(Pool.IsValidIndex(Choice) ? Pool[Choice] : NAME_None);
			}

			++OfferIndex;
		}
	}

	int32 FRunState::GetPendingRewardCount() const { return PendingRewards.Num(); }

	ERewardKind FRunState::GetPendingRewardKind(int32 ItemIndex) const
	{
		return PendingRewards.IsValidIndex(ItemIndex) ? PendingRewards[ItemIndex] : ERewardKind::AddCard;
	}

	bool FRunState::IsPendingRewardUsed(int32 ItemIndex) const
	{
		return PendingRewardsUsed.IsValidIndex(ItemIndex) ? PendingRewardsUsed[ItemIndex] : true;
	}

	int32 FRunState::GetAddOfferIndexForItem(int32 ItemIndex) const
	{
		if (!PendingRewards.IsValidIndex(ItemIndex) || PendingRewards[ItemIndex] != ERewardKind::AddCard)
		{
			return INDEX_NONE;
		}

		int32 OfferIndex = 0;
		for (int32 Index = 0; Index < ItemIndex; ++Index)
		{
			if (PendingRewards[Index] == ERewardKind::AddCard)
			{
				++OfferIndex;
			}
		}
		return OfferIndex;
	}

	bool FRunState::HasPendingRewards() const
	{
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (!IsPendingRewardUsed(Index))
			{
				return true;
			}
		}
		return false;
	}

	int32 FRunState::GetAddRewardsRemaining() const
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (PendingRewards[Index] == ERewardKind::AddCard && !IsPendingRewardUsed(Index))
			{
				++Count;
			}
		}
		return Count;
	}

	int32 FRunState::GetRemoveRewardsRemaining() const
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (PendingRewards[Index] == ERewardKind::RemoveCard && !IsPendingRewardUsed(Index))
			{
				++Count;
			}
		}
		return Count;
	}

	void FRunState::GetAddRewardOffer(int32 OfferIndex, TArray<FName>& OutCards) const
	{
		OutCards.Reset();
		if (OfferIndex < 0)
		{
			return;
		}

		for (int32 Choice = 0; Choice < RewardChoiceCount; ++Choice)
		{
			const int32 FlatIndex = OfferIndex * RewardChoiceCount + Choice;
			if (AddRewardOffers.IsValidIndex(FlatIndex))
			{
				OutCards.Add(AddRewardOffers[FlatIndex]);
			}
		}
	}

	bool FRunState::IsAddRewardUsed(int32 OfferIndex) const
	{
		if (OfferIndex < 0)
		{
			return true;
		}

		int32 Seen = 0;
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (PendingRewards[Index] != ERewardKind::AddCard)
			{
				continue;
			}
			if (Seen == OfferIndex)
			{
				return IsPendingRewardUsed(Index);
			}
			++Seen;
		}
		return true;
	}

	bool FRunState::TakeAddReward(int32 OfferIndex, int32 ChoiceIndex)
	{
		if (OfferIndex < 0 || ChoiceIndex < 0 || ChoiceIndex >= RewardChoiceCount || IsAddRewardUsed(OfferIndex))
		{
			return false;
		}

		int32 ItemIndex = INDEX_NONE;
		int32 Seen = 0;
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (PendingRewards[Index] != ERewardKind::AddCard)
			{
				continue;
			}
			if (Seen == OfferIndex)
			{
				ItemIndex = Index;
				break;
			}
			++Seen;
		}
		if (ItemIndex == INDEX_NONE || IsPendingRewardUsed(ItemIndex))
		{
			return false;
		}

		const int32 FlatIndex = OfferIndex * RewardChoiceCount + ChoiceIndex;
		if (!AddRewardOffers.IsValidIndex(FlatIndex) || AddRewardOffers[FlatIndex].IsNone())
		{
			return false;
		}

		if (PlayerDeck.Num() >= Rules::DeckSizeLimit)
		{
			return false;
		}

		const FName CardId = AddRewardOffers[FlatIndex];
		PlayerDeck.Add(CardId);
		TakenRewards.Add(CardId);
		PendingRewardsUsed[ItemIndex] = true;
		return true;
	}

	bool FRunState::TakeRemoveReward(int32 DeckIndex)
	{
		if (!PlayerDeck.IsValidIndex(DeckIndex))
		{
			return false;
		}

		int32 ItemIndex = INDEX_NONE;
		for (int32 Index = 0; Index < PendingRewards.Num(); ++Index)
		{
			if (PendingRewards[Index] == ERewardKind::RemoveCard && !IsPendingRewardUsed(Index))
			{
				ItemIndex = Index;
				break;
			}
		}
		if (ItemIndex == INDEX_NONE)
		{
			return false;
		}

		PlayerDeck.RemoveAt(DeckIndex);
		PendingRewardsUsed[ItemIndex] = true;
		return true;
	}

	FRunSaveData FRunState::ToSaveData() const
	{
		FRunSaveData Data;
		Data.Seed = Seed;
		Data.MatchIndex = MatchIndex;
		Data.LampsRemaining = LampsRemaining;
		Data.TotalTurns = TotalTurns;
		Data.ElapsedSeconds = ElapsedSeconds;
		Data.bCleared = bCleared;
		Data.PlayerDeck = PlayerDeck;
		Data.TakenRewards = TakenRewards;

		for (const ERewardKind& Kind : PendingRewards)
		{
			Data.PendingRewardKinds.Add(static_cast<uint8>(Kind));
		}
		Data.PendingRewardUsed = PendingRewardsUsed;
		Data.AddRewardOffers = AddRewardOffers;
		return Data;
	}

	bool FRunState::RestoreFromSaveData(const FRunSaveData& Data)
	{
		if (!Data.IsCompatible())
		{
			return false;
		}

		Seed = Data.Seed;
		MatchIndex = Data.MatchIndex;
		LampsRemaining = Data.LampsRemaining;
		TotalTurns = Data.TotalTurns;
		ElapsedSeconds = Data.ElapsedSeconds;
		bCleared = Data.bCleared;
		PlayerDeck = Data.PlayerDeck;
		TakenRewards = Data.TakenRewards;

		PendingRewards.Reset();
		for (const uint8 KindValue : Data.PendingRewardKinds)
		{
			PendingRewards.Add(static_cast<ERewardKind>(KindValue));
		}

		// 旧档（版本 3 之前）只有计数，没有条目：按计数补成条目
		if (PendingRewards.Num() == 0 && (Data.AddRewardsRemaining > 0 || Data.RemoveRewardsRemaining > 0))
		{
			for (int32 Index = 0; Index < Data.AddRewardsRemaining; ++Index)
			{
				PendingRewards.Add(ERewardKind::AddCard);
			}
			for (int32 Index = 0; Index < Data.RemoveRewardsRemaining; ++Index)
			{
				PendingRewards.Add(ERewardKind::RemoveCard);
			}
		}

		PendingRewardsUsed = Data.PendingRewardUsed;
		if (PendingRewardsUsed.Num() != PendingRewards.Num())
		{
			// 数量对不上就按「已领完」处理，避免出现重复领取
			PendingRewardsUsed.Init(PendingRewardsUsed.Num() > 0, PendingRewards.Num());
		}

		AddRewardOffers = Data.AddRewardOffers;
		return true;
	}

	void FRunState::Reset()
	{
		Seed = 0;
		MatchIndex = 0;
		LampsRemaining = 0;
		TotalTurns = 0;
		ElapsedSeconds = 0.0;
		bCleared = false;
		PlayerDeck.Reset();
		TakenRewards.Reset();
		PendingRewards.Reset();
		PendingRewardsUsed.Reset();
		AddRewardOffers.Reset();
	}
}
