#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWBattleWidget.h"
#include "TLWGame/TLWPileScreenWidget.h"
#include "TLWSaveLoadInGameSubsystem.h"
#include "TLWGame/TLWMainMenuWidget.h"
#include "TLWGame/TLWRewardWidget.h"
#include "TLWGame/TLWUIStackSubsystem.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWContent/TLWSession.h"
#include "TLWData/TLWCardLibraryDataTable.h"
#include "TLWGameModeBase.generated.h"

/**
 * 战斗默认 GameMode：载入 /Game/Data 的三张表，把输入转成 FSession 调用，再把状态读给 UMG。
 * 这里不写任何规则——规则全在 TLWCore / TLWRules / TLWContent。
 */
UCLASS()
class TLWGAME_API ATLWGameModeBase : public AGameModeBase, public ITLWSaveGameSource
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

	/**
	 * 初始牌组覆盖（给蓝图子类做测试用）：留空 = 用卡表里 bStarter + bInStarterDeck 的卡。
	 * 填了就用这份列表原样开局（想测 1 张牌就填 1 个 Id），卡 Id 来自 DT_Cards 的行名。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TLW|Deck")
	TArray<FName> StarterDeckOverride;

	/** 战斗界面控件类（编辑器里做的 WBP；默认指向 /Game/UI/WBP_Battle） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TLW|UI")
	TSoftClassPtr<UUserWidget> BattleWidgetClass;

	/** 主界面控件类（默认指向 /Game/UI/WBP_MainMenu；找不到就用运行时兜底布局） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TLW|UI")
	TSoftClassPtr<UUserWidget> MainMenuWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	TObjectPtr<UTLWMainMenuWidget> MainMenuWidget;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	TObjectPtr<UTLWRewardWidget> RewardWidget;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	TObjectPtr<UTLWSelectRewardWidget> SelectRewardWidget;

	/** 正在选的三选一奖励下标 */
	int32 ActiveOfferIndex = INDEX_NONE;

	/** 当前显示中的战斗界面 */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	TObjectPtr<UTLWBattleWidget> BattleWidget;

	/** 只用规则层的校验器预判能不能出（不改变状态） */
	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	int32 PreviewPlay(int32 HandIndex, int32 LaneIndex) const;

	/** ——— 存档（自动存档，玩家不能手动存） ——— */

	/** 现在自动存一次；返回是否写盘成功 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	bool AutosaveNow();

	/** 主界面「继续游戏」：读最近一次自动存档并恢复 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	bool ContinueGame();

	/** 显示战后奖励界面（两选一加牌 ×2 + 删牌 ×1），点继续才进下一场 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowRewardScreen();

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void HideRewardScreen();

	/** 结算界面：bPlayerWon 决定文字（你赢了 / 你输了）与「重打」按钮是否出现 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowEndScreen(bool bPlayerWon);

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void HideEndScreen();

	/** 显示主界面（标题 / 开始新游戏 / 继续游戏 / 退出游戏） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowMainMenu();

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void HideMainMenu();

	/** 退出游戏 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void QuitGame();

	/** 主界面「开始新游戏」：先删旧档再开新轮（避免读档读到上一轮） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	bool StartNewGame();

	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	bool HasSave() const;

	/** ITLWSaveGameSource：把当前状态交出去 / 用存档恢复 */
	virtual bool CaptureSavePayload(FTLWSavePayload& OutPayload) override;
	virtual bool ApplySavePayload(const FTLWSavePayload& InPayload) override;

	/** 把会话状态刷到界面（出牌/结束回合/换场后调用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void RefreshUI();

	/** 打开牌堆界面（PileKind 决定看哪一堆） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void OpenPileScreen(ETLWPileKind PileKind);

	/** 暂停界面：显示 / 隐藏 / 切换（Escape 与暂停按钮都走这三个） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ShowPauseMenu();

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void HidePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void TogglePauseMenu();

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	bool IsPauseMenuVisible() const;

	/** 给后续 UI/调试用：直接拿会话（只读语义由调用方自律） */
	TLW::FSession& GetSession();

private:
	bool EnsureLibraryLoaded();

	/** 取存档门面（首次调用时把自己注册成状态提供者） */
	UTLWSaveLoadInGameSubsystem* GetSaveFacade() const;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	mutable bool bSaveSourceRegistered = false;

	/** 把界面上的按钮/卡牌事件接到对局操作（AddDynamic 要求槽函数是 UFUNCTION） */
	void BindWidgetDelegates();

	UFUNCTION() void HandleEndTurnClicked();
	UFUNCTION() void HandleDeckClicked();
	UFUNCTION() void HandleDiscardClicked();
	UFUNCTION() void HandlePauseClicked();

	// —— 结算界面的三个按钮 ——
	UFUNCTION() void HandleEndPlayAgain();
	UFUNCTION() void HandleEndToMainMenu();
	UFUNCTION() void HandleEndTryAgain();
	UFUNCTION() void HandleHandCardClicked(UTLWCardWidget* Card);

	/** 手牌拖拽三段：开始画箭头、移动算落点、松手结算 */
	UFUNCTION() void HandleHandDragBegan(int32 HandIndex, FVector2D ScreenPosition);
	UFUNCTION() void HandleHandDragUpdated(int32 HandIndex, FVector2D ScreenPosition);
	UFUNCTION() void HandleHandDragEnded(int32 HandIndex, FVector2D ScreenPosition, bool bCancelled);
	UFUNCTION() void HandlePileScreenClosed();
	UFUNCTION() void HandlePauseResumeClicked();
	UFUNCTION() void HandlePauseReloadClicked();

	/** 回合演出播完：这时候才结算 / 存档 / 刷新 */
	UFUNCTION() void HandleTurnSequenceFinished();

	/** 本场若已结束就结算：通关→删档+结算界面；失败→结算界面；否则奖励/下一场。返回是否已处理 */
	bool TrySettleMatch();

	UFUNCTION() void HandleMainMenuNewGame();
	UFUNCTION() void HandleMainMenuContinue();
	UFUNCTION() void HandleMainMenuQuit();

	UFUNCTION() void HandleRewardItemChosen(int32 ItemIndex);
	UFUNCTION() void HandleRewardOpenCards(int32 OfferIndex);
	UFUNCTION() void HandleRewardOpenRemove();
	UFUNCTION() void HandleRewardContinue();
	UFUNCTION() void HandleSelectRewardChosen(int32 ChoiceIndex);
	UFUNCTION() void HandleSelectRewardBack();
	UFUNCTION() void HandleDeckSelectionConfirmed(const TArray<int32>& SelectedIndices);

	/** 用当前会话状态刷新奖励界面 */
	void RefreshRewardScreen();

	/** 卡 Id → 牌堆界面的卡面数据（奖励界面与删牌界面共用） */
	FTLWPileCardView MakeRewardCardView(FName CardId) const;

	/** UI 栈（弹层都从这里进出） */
	UTLWUIStackSubsystem* GetUIStack() const;

	/** 从 /Game/UI 加载屏幕类；失败返回 nullptr */
	TSubclassOf<UTLWUIScreen> LoadScreenClass(const TCHAR* Path) const;

	/** 栈里当前活跃的弹层（弱引用，弹出后自动失效） */
	TWeakObjectPtr<UTLWRewardWidget> ActiveRewardScreen;
	TWeakObjectPtr<UTLWSelectRewardWidget> ActiveSelectScreen;
	TWeakObjectPtr<UTLWPileScreenWidget> ActivePileScreen;
	TWeakObjectPtr<class UUserWidget> ActiveEndScreen;

	/** 界面缓存：只在数值真的变化时才推给 WBP，避免每帧重复生成文本 */
	mutable int32 LastEndTurnLabelTurn = INDEX_NONE;
	struct FTLWResourceSnapshot
	{
		int32 Energy = INDEX_NONE;
		int32 MaxEnergy = INDEX_NONE;
		int32 DrawPile = INDEX_NONE;
		int32 DiscardPile = INDEX_NONE;
	};
	mutable FTLWResourceSnapshot LastResources;

	struct FTLWBoardSlotSignature
	{
		FName CardId;
		int32 Cost = 0;
		int32 Attack = 0;
		int32 Health = 0;
		int32 Shield = 0;
		int32 RemainingAttacks = 0;
		bool bEmpty = true;

		/** 是否已经推过一次：默认构造是 false，保证首帧必定把占位卡清掉 */
		bool bInitialized = false;

		bool operator==(const FTLWBoardSlotSignature& Other) const
		{
			return bInitialized == Other.bInitialized
				&& CardId == Other.CardId && Cost == Other.Cost && Attack == Other.Attack
				&& Health == Other.Health && Shield == Other.Shield
				&& RemainingAttacks == Other.RemainingAttacks && bEmpty == Other.bEmpty;
		}
	};

	mutable FTLWBoardSlotSignature LastBoardSlots[6];
	/** 空串等于"还没推过"，用这个哨兵保证首帧一定会推一次手牌 */
	mutable FString LastHandSignature = TEXT("<未初始化>");
	mutable int32 LastScaleValue = INDEX_NONE;
	UFUNCTION() void HandlePauseMainMenuClicked();

	/** 最近一次结束回合的过程记录（演出期间持有） */
	TLW::FTLWTurnSequence PendingSequence;

	/** 上一帧显示的是哪个对手：变了就清空战报 */
	FName LastOpponentId;

	int32 DraggingHandIndex = INDEX_NONE;
	int32 PendingLaneIndex = INDEX_NONE;
	bool bPendingValid = false;

	/** 牌堆界面要显示的卡牌 */
	void CollectPileCards(ETLWPileKind PileKind, TArray<FTLWPileCardView>& OutCards);
	/** 创建并把战斗界面加进视口（失败只记日志，不影响对局） */
	bool ShowBattleWidget();

	TLW::FCardLibraryDataTable Library;
	TLW::FSession Session;

	/** 数值权威：世界里为每张上场的卡生成 Actor，规则层通过它读写攻/血/盾 */
	TUniquePtr<TLW::FGasStatsFactory> StatsFactory;
	int32 CurrentSeed = 1;
};
