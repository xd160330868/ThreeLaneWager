#pragma once

#include "CoreMinimal.h"
#include "TLWContent/TLWSaveData.h"

namespace TLW
{
	/**
	 * 轮回（第 8 节）：三场连续对战，跨场继承牌组与剩余灯，秤每场重置为开秤值。
	 * 输一场灭一盏灯并重打该场；灯尽本轮结束（第 11 节第 10 条）。
	 */
	class TLWCONTENT_API FRunState
	{
	public:
		/** 开新一轮：第 1 场、初始牌组、3 盏灯（第 8 节：重开从原始状态开始） */
		void StartNewRun(int32 InSeed, const TArray<FName>& StarterDeckCardIds);

		int32 GetSeed() const;
		int32 GetMatchIndex() const;         // 0..TotalMatches-1
		int32 GetLampsRemaining() const;
		bool IsRunOver() const;              // 灯尽
		bool IsRunCleared() const;           // 打完第三场
		int32 GetTotalTurns() const;
		/** 本轮累计用时（秒）；结算界面显示总回合数 / 用时 / 剩余灯（第 9 节第 4 条） */
		double GetElapsedSeconds() const;

		const TArray<FName>& GetPlayerDeck() const;
		const TArray<FName>& GetTakenRewards() const;

		/** 本场胜利 → 战后选牌 / 进入下一场；返回是否还有下一场 */
		bool RegisterMatchWin();
		/** 本场失败 → 灭一盏灯、重打本场；返回本轮是否已结束 */
		bool RegisterMatchLoss();

		void AddTurns(int32 Turns);
		void AddElapsedSeconds(double Seconds);
		void AddRewardCard(FName CardId);

		// —— 战后奖励（2 次三选一加牌 + 1 次删牌）——

		static constexpr int32 AddRewardCount = 2;
		static constexpr int32 RewardChoiceCount = 3;

		/** 本场胜利后发奖：从奖励池里抽 6 张当两次三选一的备选 */
		void GrantPostMatchRewards(const TArray<FName>& RewardPool, int32 InSeed);

		bool HasPendingRewards() const;
		int32 GetAddRewardsRemaining() const;
		int32 GetRemoveRewardsRemaining() const;

		/** 第 OfferIndex 次加牌奖励的三张备选 */
		void GetAddRewardOffer(int32 OfferIndex, TArray<FName>& OutCards) const;
		bool IsAddRewardUsed(int32 OfferIndex) const;

		/** 选走第 OfferIndex 次奖励里的第 ChoiceIndex 张；成功才扣次数 */
		bool TakeAddReward(int32 OfferIndex, int32 ChoiceIndex);

		/** 从牌组里删掉下标为 DeckIndex 的一张 */
		bool TakeRemoveReward(int32 DeckIndex);

		FRunSaveData ToSaveData() const;
		bool RestoreFromSaveData(const FRunSaveData& Data);

		void Reset();

	private:
		int32 Seed = 0;
		int32 MatchIndex = 0;
		int32 LampsRemaining = 0;
		int32 TotalTurns = 0;
		double ElapsedSeconds = 0.0;
		bool bCleared = false;
		TArray<FName> PlayerDeck;
		TArray<FName> TakenRewards;

		int32 AddRewardsRemaining = 0;
		int32 RemoveRewardsRemaining = 0;
		/** 展平存放：AddRewardCount × RewardChoiceCount */
		TArray<FName> AddRewardOffers;
		TArray<bool> AddRewardConsumed;
	};
}
