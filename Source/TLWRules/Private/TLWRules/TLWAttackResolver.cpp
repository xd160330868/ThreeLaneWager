#include "TLWRules/TLWAttackResolver.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWDamageResolver.h"
#include "TLWRules/TLWMatchOutcome.h"
#include "TLWRules/TLWOpponentRuleHooks.h"

namespace TLW
{
	FAttackPhaseResult FAttackResolver::ResolveAttackPhase(FCombatState& State, EFaction AttackerSide, const IOpponentRuleHook* RuleHook)
	{
		FAttackPhaseResult Result;
		if (State.GetResult() != EMatchResult::InProgress)
		{
			return Result;
		}

		FBoard& Board = State.GetBoard();
		const EFaction DefenderSide = OppositeFaction(AttackerSide);

		TArray<FCardInstance*> Attackers;
		Board.CollectInAttackOrder(AttackerSide, Attackers);

		for (FCardInstance* Attacker : Attackers)
		{
			if (Attacker == nullptr || !Attacker->IsAlive())
			{
				continue;
			}

			// 非冲锋牌进场当回合不能攻击（第 4 节：冲锋）
			if (!Attacker->CanAttackNow())
			{
				continue;
			}

			FAttackStep Step;
			Step.Lane = Attacker->Lane;
			Step.AttackerInstanceId = Attacker->InstanceId;
			Step.AttackerCardId = Attacker->Definition.Id;
			Step.AttackerSide = AttackerSide;
			Step.Damage = Attacker->GetAttack();
			++Attacker->AttacksUsedThisTurn;
			Attacker->bHasAttackedThisTurn = (Attacker->AttacksUsedThisTurn >= Attacker->AttacksPerTurn);
			Step.AttackerAttacksRemainingAfter = FMath::Max(0, Attacker->AttacksPerTurn - Attacker->AttacksUsedThisTurn);

			int32 ScalePushAmount = 0;
			FCardInstance* Defender = Board.GetCard(DefenderSide, Step.Lane);

			if (Defender != nullptr && Defender->IsAlive())
			{
				Step.VictimInstanceId = Defender->InstanceId;
				Step.VictimCardId = Defender->Definition.Id;
				const FDamageResult Damage = FDamageResolver::ApplyToCard(*Defender, Attacker->GetAttack());
				Step.bVictimDied = Damage.bLethal;
				Step.Overflow = Damage.Overflow;
				Step.VictimHealthAfter = FMath::Max(0, Defender->GetHealth());
				Step.VictimShieldAfter = FMath::Max(0, Defender->GetShield());

				if (Damage.bLethal)
				{
					// 阵亡的随从进它自己那方的弃牌堆，然后立即离场（不等 Cleanup）
					State.GetFaction(DefenderSide).Deck.Discard(*Defender);
					Board.Remove(DefenderSide, Step.Lane);
				}

				// 对位有牌时只有溢出部分推动刻度
				ScalePushAmount = Damage.Overflow;
			}
			else
			{
				// 对位为空：全额推动。人格的【抽成】只在这里生效（第 6.3 节）
				ScalePushAmount = Attacker->GetAttack();
				if (RuleHook != nullptr)
				{
					ScalePushAmount = RuleHook->ModifyEmptyLaneScalePush(State, AttackerSide, ScalePushAmount);
				}
			}

			Step.ScaleValueAfter = State.GetScale().GetValue();

			if (ScalePushAmount > 0)
			{
				Step.ScalePush = State.GetScale().Push(AttackerSide, ScalePushAmount);
				Result.TotalScalePush += Step.ScalePush;
				Step.ScaleValueAfter = State.GetScale().GetValue();
			}

			Result.Steps.Add(Step);

			// 刻度到端值立即结束本场，剩余攻击不再进行
			if (FMatchOutcome::ApplyIfDecided(State))
			{
				break;
			}
		}

		Result.Result = State.GetResult();
		return Result;
	}
}
