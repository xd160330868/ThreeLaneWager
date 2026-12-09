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
	}

	int32 FRunState::GetSeed() const { return Seed; }
	int32 FRunState::GetMatchIndex() const { return MatchIndex; }
	int32 FRunState::GetLampsRemaining() const { return LampsRemaining; }
	bool FRunState::IsRunCleared() const { return bCleared; }
	int32 FRunState::GetTotalTurns() const { return TotalTurns; }
	double FRunState::GetElapsedSeconds() const { return ElapsedSeconds; }
	const TArray<FName>& FRunState::GetPlayerDeck() const { return PlayerDeck; }
	const TArray<FName>& FRunState::GetTakenRewards() const { return TakenRewards; }

	bool FRunState::IsRunOver() const
	{
		return LampsRemaining <= 0;
	}

	bool FRunState::RegisterMatchWin()
	{
		if (bCleared)
		{
			return false;
		}

		if (MatchIndex + 1 >= Rules::TotalMatches)
		{
			bCleared = true;
			return false;
		}

		++MatchIndex;
		return true;
	}

	bool FRunState::RegisterMatchLoss()
	{
		// 灭一盏灯并重打这一场：MatchIndex 不动（第 8 节）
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

void FRunState::GrantPostMatchRewards(const TArray<FName>& RewardPool, int32 InSeed)
{
	AddRewardsRemaining = AddRewardCount;
	RemoveRewardsRemaining = 1;

	// 从奖励池里不重复地抽 AddRewardCount × RewardChoiceCount 张
	TArray<FName> Pool = RewardPool;
	FRandomStream Stream(InSeed);
	for (int32 Index = Pool.Num() - 1; Index > 0; --Index)
	{
		const int32 Swap = Stream.RandRange(0, Index);
		Pool.Swap(Index, Swap);
	}

	AddRewardOffers.Reset();
	for (int32 Index = 0; Index < AddRewardCount; ++Index)
	{
		for (int32 Choice = 0; Choice < RewardChoiceCount; ++Choice)
		{
			const int32 PoolIndex = Index * RewardChoiceCount + Choice;
			AddRewardOffers.Add(Pool.IsValidIndex(PoolIndex) ? Pool[PoolIndex] : NAME_None);
		}
	}

	AddRewardConsumed.Init(false, AddRewardCount);
}

bool FRunState::HasPendingRewards() const
{
	return AddRewardsRemaining > 0 || RemoveRewardsRemaining > 0;
}

int32 FRunState::GetAddRewardsRemaining() const
{
	return AddRewardsRemaining;
}

int32 FRunState::GetRemoveRewardsRemaining() const
{
	return RemoveRewardsRemaining;
}

void FRunState::GetAddRewardOffer(int32 OfferIndex, TArray<FName>& OutCards) const
{
	OutCards.Reset();
	if (OfferIndex < 0 || OfferIndex >= AddRewardCount)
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
	return AddRewardConsumed.IsValidIndex(OfferIndex) ? AddRewardConsumed[OfferIndex] : true;
}

bool FRunState::TakeAddReward(int32 OfferIndex, int32 ChoiceIndex)
{
	if (OfferIndex < 0 || OfferIndex >= AddRewardCount || IsAddRewardUsed(OfferIndex) || AddRewardsRemaining <= 0)
	{
		return false;
	}
	if (ChoiceIndex < 0 || ChoiceIndex >= RewardChoiceCount)
	{
		return false;
	}

	const int32 FlatIndex = OfferIndex * RewardChoiceCount + ChoiceIndex;
	if (!AddRewardOffers.IsValidIndex(FlatIndex) || AddRewardOffers[FlatIndex].IsNone())
	{
		return false;
	}

	// 牌组上限（第 5.3 节）：加不进去就不消耗这次奖励
	if (PlayerDeck.Num() >= Rules::DeckSizeLimit)
	{
		return false;
	}

	const FName CardId = AddRewardOffers[FlatIndex];
	PlayerDeck.Add(CardId);
	TakenRewards.Add(CardId);
	AddRewardConsumed[OfferIndex] = true;
	--AddRewardsRemaining;
	return true;
}

bool FRunState::TakeRemoveReward(int32 DeckIndex)
{
	if (RemoveRewardsRemaining <= 0 || !PlayerDeck.IsValidIndex(DeckIndex))
	{
		return false;
	}

	PlayerDeck.RemoveAt(DeckIndex);
	--RemoveRewardsRemaining;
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
		Data.AddRewardsRemaining = AddRewardsRemaining;
		Data.RemoveRewardsRemaining = RemoveRewardsRemaining;
		Data.AddRewardOffers = AddRewardOffers;
		Data.AddRewardConsumed = AddRewardConsumed;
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
		AddRewardsRemaining = Data.AddRewardsRemaining;
		RemoveRewardsRemaining = Data.RemoveRewardsRemaining;
		AddRewardOffers = Data.AddRewardOffers;
		AddRewardConsumed = Data.AddRewardConsumed;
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
		AddRewardsRemaining = 0;
		RemoveRewardsRemaining = 0;
		AddRewardOffers.Reset();
		AddRewardConsumed.Reset();
	}
}