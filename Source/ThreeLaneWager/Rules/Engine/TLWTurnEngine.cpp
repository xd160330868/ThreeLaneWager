#include "Rules/Engine/TLWTurnEngine.h"
#include "Rules/Engine/TLWOpponentRuleHooks.h"
#include "Rules/Model/TLWCombatState.h"

namespace TLW
{
	FTurnEngine::FTurnEngine(FCombatState& InState, IOpponentRuleHook* InRuleHook)
		: State(InState), RuleHook(InRuleHook)
	{
	}

	void FTurnEngine::StartMatch()
	{
		// TODO(第 1 天)
	}

	EPlayRejection FTurnEngine::TryPlayCard(EFaction Side, const FPlayRequest& Request)
	{
		// TODO(第 1 天)
		return EPlayRejection::None;
	}

	FAttackPhaseResult FTurnEngine::EndTurn(EFaction Side)
	{
		// TODO(第 1 天): 攻击阶段 → 清理 → 对方回合开始，返回攻击阶段记录
		return FAttackPhaseResult();
	}

	int32 FTurnEngine::DrawCards(EFaction Side, int32 Count)
	{
		// TODO(第 1 天)
		return 0;
	}

	bool FTurnEngine::IsMatchFinished() const
	{
		return State.GetResult() != EMatchResult::InProgress;
	}

	void FTurnEngine::BeginTurnFor(EFaction Side)
	{
		// TODO(第 1 天)
	}

	void FTurnEngine::TriggerTurnStartEffects(EFaction Side)
	{
		// TODO(第 2 天): 遍历己方场上 Trigger == OwnerTurnStart 的牌，按 TriggerMagnitude 加攻击
	}

	FAttackPhaseResult FTurnEngine::PerformAttackPhase(EFaction Side)
	{
		// TODO(第 1 天): 交给 FAttackResolver::ResolveAttackPhase(State, Side, RuleHook)
		return FAttackPhaseResult();
	}

	void FTurnEngine::CleanupPhase()
	{
		// TODO(第 1 天): 移除阵亡牌 + 触发人格回合结束规则
	}

	void FTurnEngine::CheckMatchEnd()
	{
		// 唯一胜负判定在 FScale::GetWinner：这里只搬运结果，不自己比较数字（第 11 节第 3 条）
		// TODO(第 1 天): State.GetResult() 仍为 InProgress 时读取 GetWinner() 并落库
	}
}
