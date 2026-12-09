#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardStats.h"

class ATLWCardActor;
class UWorld;

namespace TLW
{
	/**
	 * ICardStats 的 GAS 实现：数值读写都落在 ATLWCardActor 的 AttributeSet 上。
	 * 规则层看不到 GAS，但游戏里卡的攻/血/盾就是这套属性。
	 */
	class TLWABILITIES_API FGasCardStats : public ICardStats, public TSharedFromThis<FGasCardStats>
	{
	public:
		explicit FGasCardStats(ATLWCardActor* InActor);

		virtual int32 GetAttack() const override;
		virtual int32 GetHealth() const override;
		virtual int32 GetMaxHealth() const override;
		virtual int32 GetShield() const override;

		virtual FDamageOutcome ApplyDamage(int32 Amount) override;
		virtual void AddAttack(int32 Amount) override;
		virtual void AddShield(int32 Amount) override;
		virtual void AddHealth(int32 Amount) override;
		virtual void Heal(int32 Amount) override;

		bool IsValidStats() const;

	private:
		TWeakObjectPtr<ATLWCardActor> Actor;
	};

	/** 在世界里为一张卡生成 Actor，并返回它的 GAS 数值端口 */
	class TLWABILITIES_API FGasStatsFactory : public IMatchValueFactory
	{
	public:
		explicit FGasStatsFactory(UWorld* InWorld);

		virtual TSharedPtr<ICardStats> CreateStats(const FCardDefinition& Definition) override;
		virtual TSharedPtr<IResourcePool> CreateResourcePool(EFaction Side, int32 MaxEnergy, int32 InitialEnergy) override;
		virtual TSharedPtr<IScaleState> CreateScaleState(int32 InitialValue) override;

		int32 GetSpawnedCount() const { return SpawnedCount; }

	private:
		TWeakObjectPtr<UWorld> World;
		int32 SpawnedCount = 0;
	};
}
