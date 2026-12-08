#include "TLWCore/TLWMatchValues.h"

namespace TLW
{
	IResourcePool::~IResourcePool() = default;
	IScaleState::~IScaleState() = default;

	FPlainResourcePool::FPlainResourcePool(int32 InMaxEnergy, int32 InEnergy)
		: MaxEnergy(FMath::Max(0, InMaxEnergy))
		, Energy(FMath::Clamp(InEnergy, 0, FMath::Max(0, InMaxEnergy)))
	{
	}

	int32 FPlainResourcePool::GetEnergy() const { return Energy; }
	int32 FPlainResourcePool::GetMaxEnergy() const { return MaxEnergy; }

	void FPlainResourcePool::SetEnergy(int32 Value) { Energy = FMath::Clamp(Value, 0, MaxEnergy); }

	void FPlainResourcePool::ResetToMax() { Energy = MaxEnergy; }

	bool FPlainResourcePool::CanAfford(int32 Cost) const { return Cost >= 0 && Energy >= Cost; }

	void FPlainResourcePool::Spend(int32 Amount) { Energy = FMath::Max(0, Energy - Amount); }

	FPlainScaleState::FPlainScaleState(int32 InInitialValue) : Value(Clamp(InInitialValue)) {}

	int32 FPlainScaleState::GetValue() const { return Value; }

	void FPlainScaleState::SetValue(int32 InValue) { Value = Clamp(InValue); }

	int32 FPlainScaleState::Push(EFaction Pusher, int32 Amount)
	{
		const int32 SignedAmount = (Pusher == EFaction::Player) ? Amount : -Amount;
		const int32 Before = Value;
		Value = Clamp(Value + SignedAmount);
		return FMath::Abs(Value - Before);
	}

	EMatchResult FPlainScaleState::GetWinner() const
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

	int32 FPlainScaleState::Clamp(int32 InValue)
	{
		return FMath::Clamp(InValue, Rules::ScaleMin, Rules::ScaleMax);
	}
}
