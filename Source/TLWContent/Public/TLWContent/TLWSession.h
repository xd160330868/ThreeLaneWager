#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWSaveData.h"
#include "TLWCore/TLWOpponentProfile.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCardLibrary;
	class FMatch;
	class FRunState;

	/**
	 * 一局轮回的编排层（第 8 节）：牌组 → 三场 → 灯。
	 * 纯 C++、不认识 UMG；界面/GameMode 只调这里，规则层不认识界面。
	 */
	class TLWCONTENT_API FSession
	{
	public:
		FSession();
		~FSession();

		/** 按种子开新一轮：牌组取库里的起始牌组，第 1 场立即开局 */
		bool StartNewRun(const FCardLibrary& InLibrary, int32 InSeed, class IMatchValueFactory* StatsFactory = nullptr);
		/** 开/重开当前场；BattleSeedOverride 非 0 时用它当本场种子（读档走这条） */
		bool StartCurrentMatch(int32 BattleSeedOverride = 0);

		/** 用存档快照重建本轮，并按存档里的战斗种子把当前场重开到开局 */
		bool RestoreFromSaveData(const FCardLibrary& InLibrary, const FRunSaveData& Data, class IMatchValueFactory* StatsFactory = nullptr);

		/** 本轮种子 */
		int32 GetSeed() const;

		/** 本场战斗的种子 */
		int32 GetMatchSeed() const;

		/** 存档时应该记下的战斗阶段 */
		EBattlePhase GetBattlePhase() const;

		bool IsMatchActive() const;
		bool IsRunOver() const;
		bool IsRunCleared() const;

		FMatch* GetMatch();
		FRunState* GetRunState();
		const FOpponentProfile* GetCurrentOpponent() const;

		/** 玩家出牌：返回拒绝原因，None 表示成功 */
		EPlayRejection PlayCard(int32 HandIndex, ELane Lane);
		/** 玩家结束回合：攻击 → 清理 → 对手回合（AI 自动出牌并结束） */
		void EndPlayerTurn();

		/** 本场若已结束，把胜负落进轮回（灭灯重打 / 进入下一场 / 通关）；返回是否需要开下一场 */
		bool SettleMatchIfFinished();

	private:
		void RunOpponentTurn();

		const FCardLibrary* Library = nullptr;
		class IMatchValueFactory* StatsFactory = nullptr;
		TUniquePtr<FRunState> RunState;
		TUniquePtr<FMatch> Match;
		FOpponentProfile CurrentOpponent;
		int32 Seed = 0;
		bool bSettledForCurrentMatch = false;
	};
}
