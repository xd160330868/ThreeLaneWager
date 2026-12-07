#include "TLWCore/TLWScale.h"

namespace TLW
{
	FScale::FScale(int32 InInitialValue)
		: Value(ClampValue(InInitialValue))
	{
	}

	int32 FScale::GetValue() const
	{
		return Value;
	}

	void FScale::SetValue(int32 InValue)
	{
		Value = ClampValue(InValue);
	}

	int32 FScale::Push(EFaction Pusher, int32 Amount)
	{
		const int32 SignedAmount = (Pusher == EFaction::Player) ? Amount : -Amount;
		const int32 Before = Value;
		Value = ClampValue(Value + SignedAmount);
		return FMath::Abs(Value - Before);
	}

	bool FScale::IsDecided() const
	{
		return GetWinner() != EMatchResult::InProgress;
	}

	EMatchResult FScale::GetWinner() const
	{
		if (Value >= Rules::ScaleMax)
		{
			return EMatchResult::PlayerWon;
		}
		if (Value <= Rules::ScaleMin)
		{
			return EMatchResult::OpponentWon;
		}
		return EMatchResult::InProgress;
	}

	int32 FScale::ClampValue(int32 InValue)
	{
		return FMath::Clamp(InValue, Rules::ScaleMin, Rules::ScaleMax);
	}
}
