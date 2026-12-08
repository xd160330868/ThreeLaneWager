#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"
#include "TLWCore/TLWBoard.h"
#include "TLWCore/TLWFactionState.h"
#include "TLWCore/TLWScale.h"

namespace TLW
{
	/**
	 * 一整场对局的全部可变状态：牌桌 + 刻度秤 + 双方资源 + 阶段 + 对手回合计数。
	 * 结算逻辑全在 Rules/Engine，本类只存状态、不做判断。
	 */
	class TLWCORE_API FCombatState
	{
	public:
		/**
		 * 建立一场对局：开秤偏移与双方能量上限由人格决定（第 3 节表），
		 * 牌组各自洗牌（同种子同顺序，第 11 节第 9 条）。
		 */
		void InitializeMatch(
			int32 OpeningScale,
			const TArray<FCardDefinition>& PlayerDeck,
			int32 InPlayerMaxEnergy,
			const TArray<FCardDefinition>& OpponentDeck,
			int32 InOpponentMaxEnergy,
			int32 InSeed,
			IMatchValueFactory* StatsFactory = nullptr);

		FBoard& GetBoard();
		const FBoard& GetBoard() const;
		FScale& GetScale();
		const FScale& GetScale() const;
		FFactionState& GetFaction(EFaction Side);
		const FFactionState& GetFaction(EFaction Side) const;
		EFaction GetSideToAct() const;
		void SetSideToAct(EFaction InSide);

		EMatchPhase GetPhase() const;
		void SetPhase(EMatchPhase InPhase);
		EMatchResult GetResult() const;
		void SetResult(EMatchResult InResult);

		int32 GetTurnNumber() const;
		void IncrementTurnNumber();
		/** 对手回合计数（从 1 开始），【镐头】按偶数判定（第 6.2 节） */
		int32 GetOpponentTurnCount() const;
		void IncrementOpponentTurnCount();

		EOpponentRule GetOpponentRule() const;
		void SetOpponentRule(EOpponentRule InRule);
		int32 GetSeed() const;

		/**
		 * 造一份用于推演的副本：棋盘/手牌/牌库都复制，
		 * 但能量与卡牌数值换成**内存快照**——推演绝不能动真实的 GAS 属性。
		 */
		FCombatState MakeSimulationCopy() const;

		void Reset();

	private:
		FBoard Board;
		FScale Scale;
		FFactionState Factions[2];
		EMatchPhase Phase = EMatchPhase::NotStarted;
		EMatchResult Result = EMatchResult::InProgress;
		EFaction SideToAct = EFaction::Player;
		int32 TurnNumber = 0;
		int32 OpponentTurnCount = 0;
		EOpponentRule OpponentRule = EOpponentRule::None;
		int32 Seed = 0;
	};
}
