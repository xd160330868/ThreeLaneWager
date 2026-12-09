#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCore/TLWMatchValues.h"

namespace TLW
{
	/** 一次伤害结算的分解（第 11 节第 2 条：先扣护盾，再扣生命，溢出推秤）。 */
	struct FDamageOutcome
	{
		int32 ShieldAbsorbed = 0;
		int32 HealthLost = 0;
		int32 Overflow = 0;
		bool bLethal = false;
	};

	/**
	 * 卡牌数值的端口。
	 * 游戏里由 GAS 的 AttributeSet 实现（TLWAbilities 的 FTLWGasCardStats），
	 * 没有 UWorld 的规则推演/测试用 FPlainCardStats。规则层只认这个接口。
	 */
	class TLWCORE_API ICardStats
	{
	public:
		virtual ~ICardStats();

		virtual int32 GetAttack() const = 0;
		virtual int32 GetHealth() const = 0;
		virtual int32 GetMaxHealth() const = 0;
		virtual int32 GetShield() const = 0;

		/** 先扣护盾再扣生命，返回本次结算的分解（溢出/阵亡都在里面） */
		virtual FDamageOutcome ApplyDamage(int32 Amount) = 0;

		virtual void AddAttack(int32 Amount) = 0;
		virtual void AddShield(int32 Amount) = 0;

		/** 永久 +生命：当前生命与生命上限同时增加 */
		virtual void AddHealth(int32 Amount) = 0;

		/** 治疗：当前生命最多恢复到上限（在这里钳制，不允许超上限） */
		virtual void Heal(int32 Amount) = 0;
	};

	/** 内存实现：规则逻辑测试与 AI 推演用，不涉及 UObject。 */
	class TLWCORE_API FPlainCardStats : public ICardStats
	{
	public:
		FPlainCardStats(int32 InAttack, int32 InHealth, int32 InShield);

		virtual int32 GetAttack() const override;
		virtual int32 GetHealth() const override;
		virtual int32 GetMaxHealth() const override;
		virtual int32 GetShield() const override;
		virtual FDamageOutcome ApplyDamage(int32 Amount) override;
		virtual void AddAttack(int32 Amount) override;
		virtual void AddShield(int32 Amount) override;
		virtual void AddHealth(int32 Amount) override;
		virtual void Heal(int32 Amount) override;

	private:
		int32 Attack = 0;
		int32 Health = 0;
		int32 MaxHealth = 0;
		int32 ShieldValue = 0;
	};

	/**
	 * 数值工厂：卡牌属性、能量池、刻度秤都由它造。
	 * 游戏里由 GAS 实现（各自指向 AttributeSet），为空时规则层回落到内存实现，
	 * 于是「权威在 GAS」与「规则可单测」能同时成立。
	 */
	class TLWCORE_API IMatchValueFactory
	{
	public:
		virtual ~IMatchValueFactory();

		virtual TSharedPtr<ICardStats> CreateStats(const FCardDefinition& Definition) = 0;

		/** 一方能量池；返回空表示回落到内存实现 */
		virtual TSharedPtr<IResourcePool> CreateResourcePool(EFaction Side, int32 MaxEnergy, int32 InitialEnergy) { return nullptr; }

		/** 刻度秤；返回空表示回落到内存实现 */
		virtual TSharedPtr<IScaleState> CreateScaleState(int32 InitialValue) { return nullptr; }
	};
}
