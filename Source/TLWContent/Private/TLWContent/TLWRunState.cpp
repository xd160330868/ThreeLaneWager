#include "TLWContent/TLWRunState.h"

namespace TLW
{
	void FRunState::StartNewRun(int32 InSeed)
	{
		// TODO(第 4 天): 第 1 场、初始 12 张牌组、3 盏灯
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
		// TODO(第 4 天)
		return false;
	}

	bool FRunState::RegisterMatchWin()
	{
		// TODO(第 4 天)
		return false;
	}

	bool FRunState::RegisterMatchLoss()
	{
		// TODO(第 4 天)
		return false;
	}

	void FRunState::AddTurns(int32 Turns) { TotalTurns += Turns; }
	void FRunState::AddElapsedSeconds(double Seconds) { ElapsedSeconds += Seconds; }

	void FRunState::AddRewardCard(FName CardId)
	{
		// TODO(第 4 天): 受 DeckSizeLimit 约束
	}

	FRunSaveData FRunState::ToSaveData() const
	{
		// TODO(第 4 天)
		return FRunSaveData();
	}

	bool FRunState::RestoreFromSaveData(const FRunSaveData& Data)
	{
		// TODO(第 4 天):第 11 节第 11 条
		return false;
	}

	void FRunState::Reset() {}
}
