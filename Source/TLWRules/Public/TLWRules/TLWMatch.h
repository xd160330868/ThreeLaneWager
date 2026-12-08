#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWTurnEngine.h"

namespace TLW
{
	class IOpponentRuleHook;
	class FCardLibrary;

	/**
	 * 单场对局的门面：按人格建立状态机（第 3 节开秤偏移 / 能量），
	 * 把出牌与结束回合的调用转交给 FTurnEngine。
	 */
	class TLWRULES_API FMatch
	{
	public:
		FMatch();
		~FMatch();

		/**
		 * Profile 提供开秤值、能量、专属规则；Library 提供牌定义；
		 * PlayerDeckCardIds 是玩家这一场的牌组（跨场继承后可能已成长，第 8 节）。
		 */
		bool Setup(
			const struct FOpponentProfile& Profile,
			const FCardLibrary& InLibrary,
			const TArray<FName>& PlayerDeckCardIds,
			int32 Seed,
			TUniquePtr<class IOpponentRuleHook> InRuleHook = nullptr,
			class IMatchValueFactory* StatsFactory = nullptr);

		FCombatState& GetState();
		const FCombatState& GetState() const;
		FTurnEngine& GetTurnEngine();

		EMatchResult GetResult() const;
		bool IsFinished() const;

	private:
		FCombatState State;
		FTurnEngine Engine;
		TUniquePtr<IOpponentRuleHook> RuleHook;
	};
}
