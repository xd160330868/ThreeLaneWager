#include "Rules/Model/TLWScale.h"

namespace TLW
{
	FScale::FScale(int32 InInitialValue)
	{
		// TODO(第 1 天): Value = ClampValue(InInitialValue)
	}

	int32 FScale::GetValue() const
	{
		// TODO(第 1 天)
		return 0;
	}

	void FScale::SetValue(int32 InValue)
	{
		// TODO(第 1 天)
	}

	int32 FScale::Push(EFaction Pusher, int32 Amount)
	{
		// TODO(第 1 天): 玩家 +Amount，对手 −Amount，返回实际生效量且不越界
		return 0;
	}

	bool FScale::IsDecided() const
	{
		// TODO(第 1 天): |Value| == ScaleMax
		return false;
	}

	EMatchResult FScale::GetWinner() const
	{
		// TODO(第 1 天)
		return EMatchResult::InProgress;
	}

	int32 FScale::ClampValue(int32 InValue)
	{
		// TODO(第 1 天): 夹到 [ScaleMin, ScaleMax]
		return 0;
	}
}
