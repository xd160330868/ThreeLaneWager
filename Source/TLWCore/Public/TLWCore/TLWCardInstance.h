#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCardDefinition.h"

namespace TLW
{
	/**
	 * 场上 / 手牌 / 牌堆里的一张运行时卡。
	 * 「伤害累计在牌上」（第 4 节第 4 步）：Attack / Health / Shield 是可变状态，Definition 只读。
	 */
	struct TLWCORE_API FCardInstance
	{
		int32 InstanceId = INDEX_NONE;
		FCardDefinition Definition;
		EFaction Owner = EFaction::Player;
		ELane Lane = ELane::Left;

		int32 Attack = 0;
		int32 Health = 0;
		int32 MaxHealth = 0;
		int32 Shield = 0;

		/** 冲锋牌进场当回合即可攻击；非冲锋要等到下一个己方回合（第 4 节：冲锋） */
		bool bSummoningSick = true;
		bool bHasAttackedThisTurn = false;

		bool IsAlive() const;
		/** 「攻击 + 生命」用于【镐头】的目标挑选（第 6.2 节） */
		int32 GetPowerScore() const;
		/** 进场初始化：拷贝静态值，冲锋牌清掉召唤失调 */
		void ResetForPlay(const FCardDefinition& InDefinition, EFaction InOwner, int32 InInstanceId);
	};
}
