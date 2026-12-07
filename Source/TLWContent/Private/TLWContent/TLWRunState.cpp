#include "TLWContent/TLWRunState.h"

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
	}
}
