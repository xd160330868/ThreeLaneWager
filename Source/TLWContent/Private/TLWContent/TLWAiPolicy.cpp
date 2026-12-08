#include "TLWContent/TLWAiPolicy.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWContent/TLWAiEvaluator.h"

namespace TLW
{
	bool FAiPolicy::ChoosePlay(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, FPlayRequest& OutRequest)
	{
		TArray<FAiCandidate> Candidates = FAiEvaluator::EnumerateCandidates(State, AiSide);
		if (Candidates.Num() == 0)
		{
			return false;
		}

		int32 BestIndex = 0;
		float BestScore = 0.0f;
		for (int32 Index = 0; Index < Candidates.Num(); ++Index)
		{
			Candidates[Index].Score = FAiEvaluator::ScoreCandidate(Candidates[Index], Weights);
			if (Index == 0 || Candidates[Index].Score > BestScore)
			{
				BestScore = Candidates[Index].Score;
				BestIndex = Index;
			}
		}

		// 枚举顺序 = 手牌下标 × 左→中→右，严格大于才替换 → 并列时结果确定（第 11 节第 9 条）
		OutRequest = Candidates[BestIndex].Request;
		return true;
	}

	void FAiPolicy::PlanTurn(const FCombatState& State, EFaction AiSide, const FAiWeights& Weights, TArray<FPlayRequest>& OutPlays)
	{
		OutPlays.Reset();

		// 模拟副本：端口全部换成内存快照，推演不能花掉真实能量/伤害真实卡牌
		FCombatState Simulation = State.MakeSimulationCopy();
		FTurnEngine Engine(Simulation, nullptr);

		for (int32 Step = 0; Step < Rules::HandLimit; ++Step)
		{
			FPlayRequest Play;
			if (!ChoosePlay(Simulation, AiSide, Weights, Play))
			{
				break;
			}
			if (Engine.TryPlayCard(AiSide, Play) != EPlayRejection::None)
			{
				break;
			}
			OutPlays.Add(Play);
		}
	}
}
