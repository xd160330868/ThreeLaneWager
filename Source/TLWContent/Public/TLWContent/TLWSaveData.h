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
		static constexpr int32 CurrentVersion = 4;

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

		/** 待领奖励条目（每个数字是一个 ERewardKind）；顺序即界面按钮顺序 */
		TArray<uint8> PendingRewardKinds;
		TArray<bool> PendingRewardUsed;

		/** 兼容旧档（版本 ≤3）的计数 */
		int32 AddRewardsRemaining = 0;

		/** 战后奖励还剩几次「删一张牌」 */
		int32 RemoveRewardsRemaining = 0;

		/** 两次加牌奖励各自的三张备选（已经用掉的那次记为已消耗） */
		TArray<FName> AddRewardOffers;
		TArray<bool> AddRewardConsumed;

		bool Serialize(FArchive& Ar);
		bool IsCompatible() const;
	};
}
