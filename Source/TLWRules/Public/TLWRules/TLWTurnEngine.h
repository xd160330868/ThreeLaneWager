#pragma once

#include "CoreMinimal.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;
	class IOpponentRuleHook;

	/**
	 * 回合流程（第 4 节 1–7 步）：抽牌 / 能量重置 → 出牌 → 结束回合 → 攻击阶段 →
	 * 结算清理 → 交给对方。这是规则层唯一的「推进器」，UI 只能调它。
	 */
	class TLWRULES_API FTurnEngine
	{
	public:
		FTurnEngine(FCombatState& InState, IOpponentRuleHook* InRuleHook);

		/** 人格钩子由上层（FMatch / 内容层）装配，引擎只调用不自造 */
		void SetRuleHook(IOpponentRuleHook* InRuleHook);

		/** 开局：起手手牌、能量、阶段置为 TurnStart */
		void StartMatch();

		/** 出牌请求的统一入口，非法时返回原因且不改状态 */
		EPlayRejection TryPlayCard(EFaction Side, const FPlayRequest& Request);

		/**
		 * 结束当前方回合：攻击阶段 → 清理 → 对方回合开始。
		 * 返回该方这一阶段的结算记录——测试与表现层都靠它，所以不能返回 void。
		 */
		FAttackPhaseResult EndTurn(EFaction Side);

		/** 抽牌（含抽牌堆洗回、手牌上限 6 溢出丢弃），第 11 节第 6 条 */
		int32 DrawCards(EFaction Side, int32 Count);

		bool IsMatchFinished() const;

	private:
		void BeginTurnFor(EFaction Side, bool bDrawCard = true);
		/** 回合开始类效果（第 4 节第 1 步）：遍历己方场上带 ETriggerKind 的牌逐个触发 */
		void TriggerTurnStartEffects(EFaction Side);

		/** 回合结束类效果：例如「结束时让己方所有随从获得冲锋」 */
		void TriggerTurnEndEffects(EFaction Side);

		/** 按触发时机扫场上己方卡 */
		void TriggerEffects(EFaction Side, ETriggerKind TriggerKind);
		FAttackPhaseResult PerformAttackPhase(EFaction Side);
		void CleanupPhase();
		void CheckMatchEnd();

		FCombatState& State;
		IOpponentRuleHook* RuleHook = nullptr;
	};
}
