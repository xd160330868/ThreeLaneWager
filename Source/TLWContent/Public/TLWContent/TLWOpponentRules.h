#pragma once

#include "CoreMinimal.h"
#include "TLWRules/TLWOpponentRuleHooks.h"

namespace TLW
{
	/** 【镐头】屠夫：对手回合计数为偶数时，摧毁玩家场上「攻击 + 生命」最高的一张，并列取最左（第 6.2 节） */
	class TLWCONTENT_API FPickaxeRule : public IOpponentRuleHook
	{
	public:
		virtual EOpponentRule GetRuleId() const override;
		virtual FText GetRulesText() const override;
		virtual void OnOpponentTurnEnd(FCombatState& State, int32 OpponentTurnCount) override;
	};

	/** 【抽成】庄家：玩家空路造成的刻度推动量翻倍（第 6.3 节） */
	class TLWCONTENT_API FCutRule : public IOpponentRuleHook
	{
	public:
		virtual EOpponentRule GetRuleId() const override;
		virtual FText GetRulesText() const override;
		virtual int32 ModifyEmptyLaneScalePush(const FCombatState& State, EFaction Attacker, int32 BasePush) const override;
	};

	/** 按人格的规则 ID 造钩子；None 返回一个空钩子，保证调用点不用判空 */
	TLWCONTENT_API TUniquePtr<IOpponentRuleHook> CreateOpponentRuleHook(EOpponentRule Rule);
}
