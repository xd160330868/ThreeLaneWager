#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWMatchValues.h"

class ATLWSideActor;
class ATLWMatchActor;

namespace TLW
{
	/** IResourcePool 的 GAS 实现：能量读写落在 ATLWSideActor 的 AttributeSet 上 */
	class TLWABILITIES_API FGasResourcePool : public IResourcePool
	{
	public:
		explicit FGasResourcePool(ATLWSideActor* InActor);

		virtual int32 GetEnergy() const override;
		virtual int32 GetMaxEnergy() const override;
		virtual void SetEnergy(int32 Value) override;
		virtual void ResetToMax() override;
		virtual bool CanAfford(int32 Cost) const override;
		virtual void Spend(int32 Amount) override;

	private:
		TWeakObjectPtr<ATLWSideActor> Actor;
	};

	/** IScaleState 的 GAS 实现：刻度落在 ATLWMatchActor 的 AttributeSet 上 */
	class TLWABILITIES_API FGasScaleState : public IScaleState
	{
	public:
		explicit FGasScaleState(ATLWMatchActor* InActor);

		virtual int32 GetValue() const override;
		virtual void SetValue(int32 Value) override;
		virtual int32 Push(EFaction Pusher, int32 Amount) override;
		virtual EMatchResult GetWinner() const override;

	private:
		TWeakObjectPtr<ATLWMatchActor> Actor;
	};
}
