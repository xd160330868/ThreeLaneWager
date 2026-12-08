#pragma once

#include "CoreMinimal.h"
#include "Serialization/Archive.h"

namespace TLW
{
	/** 存档时这场战斗处在哪一步 */
	enum class EBattlePhase : uint8
	{
		/** 战斗进行中（读档后按同一个 BattleSeed 重开到开局） */
		InBattle,
		/** 战斗已结束，等待选奖励 */
		ChoosingReward,
		/** 战斗已完成并结算，等待进入下一场 */
		BattleFinished,
	};

	/** 存档快照（第 8 节末、第 11 节第 11 条）：场次、牌组、剩余灯、随机种子、本场开局信息。 */
	struct TLWCONTENT_API FRunSaveData
	{
		static constexpr int32 CurrentVersion = 2;

		int32 SaveVersion = CurrentVersion;
		int32 Seed = 0;
		int32 MatchIndex = 0;

		/** 本场战斗的随机种子（Rules::MakeMatchSeed(Seed, MatchIndex)）；读档用它重开战斗 */
		int32 BattleSeed = 0;

		/** 存档时这场战斗的阶段 */
		EBattlePhase BattlePhase = EBattlePhase::InBattle;

		/** 本场对手的人格 Id（读档时用来核对是不是同一场） */
		FName OpponentId;

		int32 LampsRemaining = 3;
		int32 TotalTurns = 0;
		double ElapsedSeconds = 0.0;
		bool bCleared = false;

		TArray<FName> PlayerDeck;
		TArray<FName> TakenRewards;

		bool Serialize(FArchive& Ar);
		bool IsCompatible() const;
	};
}
