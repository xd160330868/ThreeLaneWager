#include "Rules/Opponent/TLWOpponentRules.h"
#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	EOpponentRule FPickaxeRule::GetRuleId() const { return EOpponentRule::Pickaxe; }

	FText FPickaxeRule::GetRulesText() const
	{
		return NSLOCTEXT("ThreeLaneWager", "PickaxeRule", "镐头：每第 2 个对手回合结束，摧毁你最强者（攻击+生命最高，并列取最左）。");
	}

	void FPickaxeRule::OnOpponentTurnEnd(FCombatState& State, int32 OpponentTurnCount)
	{
		// TODO(第 2 天): 偶数回合触发，目标按 GetPowerScore 取最大、并列取最左
	}

	EOpponentRule FCutRule::GetRuleId() const { return EOpponentRule::Cut; }

	FText FCutRule::GetRulesText() const
	{
		return NSLOCTEXT("ThreeLaneWager", "CutRule", "抽成：你的空路造成的刻度推动量翻倍。");
	}

	int32 FCutRule::ModifyEmptyLaneScalePush(const FCombatState& State, EFaction Attacker, int32 BasePush) const
	{
		// TODO(第 2 天): 仅对玩家（Attacker == Player）的空路推动 ×2
		return BasePush;
	}

	TUniquePtr<IOpponentRuleHook> CreateOpponentRuleHook(EOpponentRule Rule)
	{
		// TODO(第 2 天): 按 Rule 返回对应钩子
		return nullptr;
	}
}
