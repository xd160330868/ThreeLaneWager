#include "TLWAbilities/TLWGasMatchValues.h"

#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "TLWAbilities/TLWMatchActor.h"
#include "TLWAbilities/TLWMatchAttributeSet.h"
#include "TLWAbilities/TLWSideActor.h"
#include "TLWAbilities/TLWSideAttributeSet.h"

namespace TLW
{
	FGasResourcePool::FGasResourcePool(ATLWSideActor* InActor) : Actor(InActor) {}

	int32 FGasResourcePool::GetEnergy() const
	{
		return (Actor.IsValid() && Actor->GetSideAttributes() != nullptr)
			? FMath::RoundToInt(Actor->GetSideAttributes()->GetEnergy())
			: 0;
	}

	int32 FGasResourcePool::GetMaxEnergy() const
	{
		return (Actor.IsValid() && Actor->GetSideAttributes() != nullptr)
			? FMath::RoundToInt(Actor->GetSideAttributes()->GetMaxEnergy())
			: 0;
	}

	void FGasResourcePool::SetEnergy(int32 Value)
	{
		if (Actor.IsValid() && Actor->GetTLWAbilitySystemComponent() != nullptr)
		{
			Actor->GetTLWAbilitySystemComponent()->SetBaseAttributeValue(
				Actor->GetSideAttributes()->GetEnergyAttribute(), static_cast<float>(Value));
		}
	}

	void FGasResourcePool::ResetToMax()
	{
		SetEnergy(GetMaxEnergy());
	}

	bool FGasResourcePool::CanAfford(int32 Cost) const { return Cost >= 0 && GetEnergy() >= Cost; }

	void FGasResourcePool::Spend(int32 Amount) { SetEnergy(FMath::Max(0, GetEnergy() - Amount)); }

	FGasScaleState::FGasScaleState(ATLWMatchActor* InActor) : Actor(InActor) {}

	int32 FGasScaleState::GetValue() const
	{
		return (Actor.IsValid() && Actor->GetMatchAttributes() != nullptr)
			? FMath::RoundToInt(Actor->GetMatchAttributes()->GetTrustScale())
			: 0;
	}

	void FGasScaleState::SetValue(int32 InValue)
	{
		if (Actor.IsValid() && Actor->GetTLWAbilitySystemComponent() != nullptr)
		{
			Actor->GetTLWAbilitySystemComponent()->SetBaseAttributeValue(
				Actor->GetMatchAttributes()->GetTrustScaleAttribute(), static_cast<float>(InValue));
		}
	}

	int32 FGasScaleState::Push(EFaction Pusher, int32 Amount)
	{
		const int32 Before = GetValue();
		const int32 SignedAmount = (Pusher == EFaction::Player) ? Amount : -Amount;
		SetValue(Before + SignedAmount);
		return FMath::Abs(GetValue() - Before);
	}

	EMatchResult FGasScaleState::GetWinner() const
	{
		const int32 Value = GetValue();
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
}
