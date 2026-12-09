#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardDefinition.h"
#include "TLWCore/TLWCardStats.h"

namespace TLW
{
	/**
	 * 手牌 / 牌堆 / 场上的一张卡。
	 * 攻/血/盾不再存在这里：数值走 ICardStats 端口（游戏里是 GAS 的 AttributeSet）。
	 */
	struct TLWCORE_API FCardInstance
	{
		int32 InstanceId = INDEX_NONE;
		FCardDefinition Definition;
		EFaction Owner = EFaction::Player;
		ELane Lane = ELane::Left;

		/** 数值来源；抽牌时由 FDeck 按注入的工厂创建 */
		TSharedPtr<ICardStats> Stats;

		/** 冲锋牌进场当回合即可攻击；非冲锋要等到下一个己方回合（第 4 节：冲锋） */
		bool bSummoningSick = true;
		bool bHasAttackedThisTurn = false;

		/** 本回合已攻击次数 / 本回合允许次数（次数 > 1 供未来的「一回合两次」机制用） */
		int32 AttacksUsedThisTurn = 0;
		int32 AttacksPerTurn = 1;

		/** 现在能不能攻击：活着、没过召唤失调、本回合还有攻击次数 */
		bool CanAttackNow() const;

		int32 GetAttack() const;
		int32 GetHealth() const;
		int32 GetShield() const;
		int32 GetMaxHealth() const;

		/** 在场存活：血量 > 0（法术没有生命值，不能用它判断） */
	bool IsAlive() const;

	/** 手牌可出：数值存在即可（法术卡血量天然为 0，但完全合法） */
	bool IsPlayable() const;
		/** 「攻击 + 生命」用于【镐头】的目标挑选（第 6.2 节） */
		int32 GetPowerScore() const;

		/** 把数值换成当前值的内存快照：AI 推演/复制局面时用，避免共享真实 AttributeSet */
		void SnapshotStats();

		/** 一次伤害结算（先盾后血），返回值含溢出与阵亡 */
		FDamageOutcome ApplyDamage(int32 Amount);
		void AddAttack(int32 Amount);
		void AddShield(int32 Amount);
		/** 永久 +生命（同时提升上限） */
		void AddHealth(int32 Amount);
		/** 治疗，恢复到不超过上限 */
		void Heal(int32 Amount);

		/**
		 * 进场初始化：拷贝静态值，冲锋牌清掉召唤失调。
		 * StatsFactory 为空时用内存实现（规则测试），非空时由它造数值（GAS）。
		 */
		void ResetForPlay(const FCardDefinition& InDefinition, EFaction InOwner, int32 InInstanceId, IMatchValueFactory* StatsFactory = nullptr);
	};
}
