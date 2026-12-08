#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWContent/TLWSession.h"
#include "TLWData/TLWCardLibraryDataTable.h"
#include "TLWGameModeBase.generated.h"

/**
 * 战斗默认 GameMode：载入 /Game/Data 的三张表，把输入转成 FSession 调用，再把状态读给 UMG。
 * 这里不写任何规则——规则全在 TLWCore / TLWRules / TLWContent。
 */
UCLASS()
class TLWGAME_API ATLWGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATLWGameModeBase();

	virtual void BeginPlay() override;

	/** 载入数据表并开新一轮；返回 false 通常是 /Game/Data 的表缺失 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Session")
	bool StartNewRun(int32 Seed);

	/** 重开当前场（也用于输一场灭灯后的重打） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Session")
	bool RestartCurrentMatch();

	/** 出牌：LaneIndex 0/1/2 = 左/中/右；OutRejection 是拒绝原因（0 = 成功） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Session")
	bool PlayCard(int32 HandIndex, int32 LaneIndex, int32& OutRejection);

	/** 结束玩家回合：自动跑完对手回合与回合清理 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Session")
	void EndPlayerTurn();

	/** 本场若已结束则结算轮回；返回是否已自动开下一场 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Session")
	bool AdvanceAfterMatch();

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	int32 GetScaleValue() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	int32 GetPlayerEnergy() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	int32 GetPlayerHandSize() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	int32 GetMatchIndex() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	int32 GetLampsRemaining() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	bool IsMatchActive() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	bool IsRunOver() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	bool IsRunCleared() const;

	UFUNCTION(BlueprintPure, Category = "TLW|State")
	FText GetOpponentName() const;

	/** 人格的专属规则文案，必须在战斗界面常显（设计第 6 节末） */
	UFUNCTION(BlueprintPure, Category = "TLW|State")
	FText GetOpponentRulesText() const;

	/** 给后续 UI/调试用：直接拿会话（只读语义由调用方自律） */
	TLW::FSession& GetSession();

private:
	bool EnsureLibraryLoaded();

	TLW::FCardLibraryDataTable Library;
	TLW::FSession Session;

	/** 数值权威：世界里为每张上场的卡生成 Actor，规则层通过它读写攻/血/盾 */
	TUniquePtr<TLW::FGasStatsFactory> StatsFactory;
	int32 CurrentSeed = 1;
};
