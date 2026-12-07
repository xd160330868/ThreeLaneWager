#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWAiCandidate.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;

	/**
	 * 对手回合的决策循环（第 7 节）：取分最高的候选反复执行，直到能量不足或无法出牌。
	 * 同一局面必须输出确定结果（第 11 节第 9 条）：并列时按手牌下标、再按 左→中→右 定序。
	 */
	class TLWCONTENT_API FAiPolicy
	{
	public:
		/** 选出本次出牌；无合法出牌返回 false */
		static bool ChoosePlay(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, FPlayRequest& OutRequest);

		/** 对手整个回合的出牌序列（供测试固定局面回放） */
		static void PlanTurn(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, TArray<FPlayRequest>& OutPlays);
	};
}
