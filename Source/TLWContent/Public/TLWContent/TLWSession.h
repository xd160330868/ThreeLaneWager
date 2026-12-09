#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWSaveData.h"
#include "TLWRules/TLWAttackResolver.h"
#include "TLWCore/TLWOpponentProfile.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCardLibrary;
	class FMatch;
	class FRunState;

	/** 对手这一次出牌（演出用记录） */
	struct TLWCONTENT_API FTLWOpponentPlay
	{
		FName CardId;
		FText DisplayName;
		ELane Lane = ELane::Left;
		int32 Cost = 0;
		bool bWasMinion = true;

		/** 上场后的显示数值（界面在「对手出牌」这一步就能把它摆上去） */
		int32 Attack = 0;
		int32 Health = 0;
		int32 Shield = 0;
		FText Description;
	};

	/**
	 * 玩家结束回合后发生的一整段过程。
	 * 规则层一次性算完，界面照着这份记录逐步播放（事件队列 + 定时器）。
	 */
	struct TLWCONTENT_API FTLWTurnSequence
	{
		/** 玩家方攻击阶段 */
		FAttackPhaseResult PlayerAttack;

		/** 对手出了哪些牌（按顺序） */
		TArray<FTLWOpponentPlay> OpponentPlays;

		/** 对手方攻击阶段 */
		FAttackPhaseResult OpponentAttack;

		/** 玩家新回合开场：每格还剩几次攻击（演出到「回到你的回合」时按这个点亮 ●） */
		TArray<int32> PlayerAttackDotsAfter;

		/** 玩家新回合开场：抽了几张、能量、回合数 */
		int32 PlayerDrawnCards = 0;
		int32 PlayerEnergyAfter = 0;
		int32 PlayerTurnNumberAfter = 0;

		bool bMatchFinished = false;
		EMatchResult Result = EMatchResult::InProgress;
	};

	/**
	 * 一局轮回的编排层（第 8 节）：牌组 → 三场 → 灯。
	 * 纯 C++、不认识 UMG；界面/GameMode 只调这里，规则层不认识界面。
	 */
	class TLWCONTENT_API FSession
	{
	public:
		FSession();
		~FSession();

		/**
		 * 按种子开新一轮：初始牌组由调用方给出（蓝图覆盖列表 / 数据资产），第 1 场立即开局。
		 * 牌组里可以有重复的卡 Id（例如三张陷阱）。
		 */
		bool StartNewRun(const FCardLibrary& InLibrary, int32 InSeed, const TArray<FName>& InDeck, class IMatchValueFactory* StatsFactory = nullptr);

		/** 便捷重载：用库自带的初始牌组（测试库用；数据表实现返回空，所以游戏里要走上面那个） */
		bool StartNewRun(const FCardLibrary& InLibrary, int32 InSeed, class IMatchValueFactory* StatsFactory = nullptr);
		/** 开/重开当前场；BattleSeedOverride 非 0 时用它当本场种子（读档走这条） */
		bool StartCurrentMatch(int32 BattleSeedOverride = 0);

		/** 用存档快照重建本轮，并按存档里的战斗种子把当前场重开到开局 */
		bool RestoreFromSaveData(const FCardLibrary& InLibrary, const FRunSaveData& Data, class IMatchValueFactory* StatsFactory = nullptr);

		// —— 战后奖励（2 次三选一加牌 + 1 次删牌）——

		/** 本场胜利后发奖（结算胜利时自动调用） */
		void GrantRewardsIfWon();

		/** 奖励条目（=界面按钮）：数量、类别、是否已用 */
		int32 GetPendingRewardCount() const;
		ERewardKind GetPendingRewardKind(int32 ItemIndex) const;
		bool IsPendingRewardUsed(int32 ItemIndex) const;

		/** 结束奖励选择：没领的条目作废，之后的存档不再停在「选奖励」阶段 */
		void ClosePendingRewards();
		int32 GetAddOfferIndexForItem(int32 ItemIndex) const;

		bool HasPendingRewards() const;
		int32 GetAddRewardsRemaining() const;
		int32 GetRemoveRewardsRemaining() const;
		void GetAddRewardOffer(int32 OfferIndex, TArray<FName>& OutCards) const;
		bool IsAddRewardUsed(int32 OfferIndex) const;
		bool TakeAddReward(int32 OfferIndex, int32 ChoiceIndex);
		bool TakeRemoveReward(int32 DeckIndex);

		/** 当前牌组（奖励界面要列出来给玩家删） */
		const TArray<FName>* GetRunDeck() const;

		/** 卡库（界面用来把卡 Id 翻成显示名） */
		const FCardLibrary* GetLibrary() const { return Library; }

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
		/** 玩家结束回合：攻击 → 清理 → 对手回合（AI 自动出牌并结束）；返回整段过程的记录供界面演出 */
		FTLWTurnSequence EndPlayerTurn();

		/** 本场若已结束，把胜负落进轮回（灭灯重打 / 进入下一场 / 通关）；返回是否需要开下一场 */
		bool SettleMatchIfFinished();

	private:
		void RunOpponentTurn(FTLWTurnSequence& InOutSequence);

		const FCardLibrary* Library = nullptr;
		class IMatchValueFactory* StatsFactory = nullptr;
		TUniquePtr<FRunState> RunState;
		TUniquePtr<FMatch> Match;
		FOpponentProfile CurrentOpponent;
		int32 Seed = 0;
		bool bSettledForCurrentMatch = false;
	};
}
