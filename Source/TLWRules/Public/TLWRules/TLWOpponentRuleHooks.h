#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;

	/**
	 * 人格专属规则的挂载点（第 6 节）。
	 * 两条已知规则各有一个钩子位置：回合结束触发（镐头）与刻度推动修正（抽成）。
	 */
	class TLWRULES_API IOpponentRuleHook
	{
	public:
		virtual ~IOpponentRuleHook() = default;

		virtual EOpponentRule GetRuleId() const = 0;
		virtual FText GetRulesText() const = 0;

		/** 对手回合结束时触发，OpponentTurnCount 为该回合计数（第 6.2 节偶数判定） */
		virtual void OnOpponentTurnEnd(FCombatState& State, int32 OpponentTurnCount) {}

		/** 修正「某方空路造成的刻度推动量」（第 6.3 节【抽成】） */
		virtual int32 ModifyEmptyLaneScalePush(const FCombatState& State, EFaction Attacker, int32 BasePush) const
		{
			return BasePush;
		}
	};
}
