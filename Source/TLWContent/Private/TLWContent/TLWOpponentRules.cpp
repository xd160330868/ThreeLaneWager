#include "TLWContent/TLWOpponentRules.h"

#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	EOpponentRule FPickaxeRule::GetRuleId() const { return EOpponentRule::Pickaxe; }

	FText FPickaxeRule::GetRulesText() const
	{
		return NSLOCTEXT("ThreeLaneWager", "PickaxeRule", "镐头：每第 3 个对手回合结束，摧毁你最强者（攻击+生命最高，并列取最左）。");
	}

	void FPickaxeRule::OnOpponentTurnEnd(FCombatState& State, int32 OpponentTurnCount)
	{
		// 每第 3 个对手回合才触发：原来第 2 回合就白嫖一张牌，玩家没有翻盘窗口
		if (OpponentTurnCount <= 0 || (OpponentTurnCount % 3) != 0)
		{
			return;
		}

		FBoard& Board = State.GetBoard();
		ELane BestLane = ELane::Left;
		int32 BestScore = 0;
		bool bFound = false;

		for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
		{
			const ELane Lane = static_cast<ELane>(LaneIndex);
			const FCardInstance* Card = Board.GetCard(EFaction::Player, Lane);
			if (Card == nullptr || !Card->IsAlive())
			{
				continue;
			}

			const int32 Score = Card->GetPowerScore();
			if (!bFound || Score > BestScore)
			{
				BestScore = Score;
				BestLane = Lane;
				bFound = true;
			}
		}

		if (bFound)
		{
			Board.Remove(EFaction::Player, BestLane);
		}
	}

	EOpponentRule FCutRule::GetRuleId() const { return EOpponentRule::Cut; }

	FText FCutRule::GetRulesText() const
	{
		return NSLOCTEXT("ThreeLaneWager", "CutRule", "抽成：你的空路造成的刻度推动量翻倍。");
	}

	int32 FCutRule::ModifyEmptyLaneScalePush(const FCombatState& State, EFaction Attacker, int32 BasePush) const
	{
		if (Attacker != EFaction::Player || BasePush <= 0)
		{
			return BasePush;
		}
		return BasePush * 2;
	}

	TUniquePtr<IOpponentRuleHook> CreateOpponentRuleHook(EOpponentRule Rule)
	{
		switch (Rule)
		{
		case EOpponentRule::Pickaxe:
			return MakeUnique<FPickaxeRule>();
		case EOpponentRule::Cut:
			return MakeUnique<FCutRule>();
		case EOpponentRule::None:
		default:
			return nullptr;
		}
	}
}
