#pragma once

#include "CoreMinimal.h"
#include "Serialization/Archive.h"

namespace TLW
{
	/** 存档快照（第 8 节末、第 11 节第 11 条）：场次、牌组、剩余灯、随机种子。 */
	struct TLWCONTENT_API FRunSaveData
	{
		static constexpr int32 CurrentVersion = 1;

		int32 SaveVersion = CurrentVersion;
		int32 Seed = 0;
		int32 MatchIndex = 0;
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
