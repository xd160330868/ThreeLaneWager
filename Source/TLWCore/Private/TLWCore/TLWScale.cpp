#include "TLWCore/TLWScale.h"

namespace TLW
{
	FScale::FScale(int32 InInitialValue)
		: State(MakeShared<FPlainScaleState>(InInitialValue))
	{
	}

	FScale::FScale(TSharedPtr<IScaleState> InState)
		: State(InState.IsValid() ? InState : MakeShared<FPlainScaleState>(0))
	{
	}

	int32 FScale::GetValue() const { return State->GetValue(); }

	void FScale::SetValue(int32 InValue) { State->SetValue(InValue); }

	int32 FScale::Push(EFaction Pusher, int32 Amount) { return State->Push(Pusher, Amount); }

	bool FScale::IsDecided() const { return State->GetWinner() != EMatchResult::InProgress; }

	EMatchResult FScale::GetWinner() const { return State->GetWinner(); }

	int32 FScale::ClampValue(int32 InValue) { return FPlainScaleState::Clamp(InValue); }
}
