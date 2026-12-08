#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	/**
	 * 一方能量的端口（第 3 节：每回合能量）。
	 * 游戏里由 GAS 的 UTLWSideAttributeSet 实现，测试与推演用内存实现。
	 */
	class TLWCORE_API IResourcePool
	{
	public:
		virtual ~IResourcePool();

		virtual int32 GetEnergy() const = 0;
		virtual int32 GetMaxEnergy() const = 0;
		virtual void SetEnergy(int32 Value) = 0;
		/** 回合开始：能量重置为上限 */
		virtual void ResetToMax() = 0;
		virtual bool CanAfford(int32 Cost) const = 0;
		virtual void Spend(int32 Amount) = 0;
	};

	/** 内存实现：规则测试 / AI 推演 */
	class TLWCORE_API FPlainResourcePool : public IResourcePool
	{
	public:
		FPlainResourcePool(int32 InMaxEnergy, int32 InEnergy = 0);

		virtual int32 GetEnergy() const override;
		virtual int32 GetMaxEnergy() const override;
		virtual void SetEnergy(int32 Value) override;
		virtual void ResetToMax() override;
		virtual bool CanAfford(int32 Cost) const override;
		virtual void Spend(int32 Amount) override;

	private:
		int32 MaxEnergy = 0;
		int32 Energy = 0;
	};

	/**
	 * 刻度秤的端口（第 2 节：−10 … +10，到端即停不越界）。
	 * 游戏里由 GAS 的 UTLWMatchAttributeSet 实现——这样 GE 也能直接推秤。
	 */
	class TLWCORE_API IScaleState
	{
	public:
		virtual ~IScaleState();

		virtual int32 GetValue() const = 0;
		virtual void SetValue(int32 Value) = 0;
		/** 按推动者推格，返回实际生效格数（端值处截断） */
		virtual int32 Push(EFaction Pusher, int32 Amount) = 0;
		virtual EMatchResult GetWinner() const = 0;
	};

	/** 内存实现 */
	class TLWCORE_API FPlainScaleState : public IScaleState
	{
	public:
		explicit FPlainScaleState(int32 InInitialValue = 0);

		virtual int32 GetValue() const override;
		virtual void SetValue(int32 Value) override;
		virtual int32 Push(EFaction Pusher, int32 Amount) override;
		virtual EMatchResult GetWinner() const override;

		static int32 Clamp(int32 Value);

	private:
		int32 Value = 0;
	};
}
