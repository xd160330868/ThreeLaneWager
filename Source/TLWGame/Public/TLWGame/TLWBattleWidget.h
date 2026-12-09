#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWContent/TLWSession.h"
#include "Components/Button.h"
#include "TLWCore/TLWRulesTypes.h"
#include "TLWBattleWidget.generated.h"

class UTextBlock;
class UProgressBar;
class UTLWCardWidget;
class UTLWActionButtonWidget;
class UTLWPileButtonWidget;
class UTLWPileScreenWidget;
class UTLWPauseMenuWidget;
class UTLWHandWidget;
class UTLWAimLayer;
class UBorder;
class UCanvasPanel;
class UScrollBox;
class UVerticalBox;

/** 一整个回合过程播放结束（GameMode 在这里才做结算 / 存档 / 刷新） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWTurnSequenceFinished);

/**
 * 战斗界面的 C++ 基类（`WBP_Battle` 的父类）。
 * 只做「把控件暴露出来 + 把值写进控件」，不认识规则层；数据由 GameMode 灌。
 */
UCLASS(Abstract)
class TLWGAME_API UTLWBattleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 秤：数值 + 归一化位置（0 = −10，0.5 = 0，1 = +10） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetScale(int32 Value, float Normalized);

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetOpponentInfo(const FText& Name, const FText& RulesText);

	/** 资源栏：对手牌库、剩余灯、能量（牌堆张数由按钮自己显示） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetResources(int32 OpponentDeckCount, int32 Lamps, int32 Energy, int32 MaxEnergy, int32 DrawCount, int32 DiscardCount);

	/** 场上一个卡位：bEmpty 时显示空态（EFaction/ELane 是纯 C++ 枚举，只能 C++ 调） */
	void SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description, bool bIsMinion = true, int32 RemainingAttacks = 0, int32 MaxAttacks = 1);

	/** 过渡用：旧固定 5 格手牌（HandWidget 就位后不再使用） */
	void SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description, bool bIsMinion = true);

	/** 取某个手牌控件的点击事件（GameMode 绑出牌逻辑用） */
	UTLWCardWidget* GetHandCardWidget(int32 Index) const;

	/** 手牌区（动态创建卡牌的那块），由 UTLWHandWidget 承担 */
	UTLWHandWidget* GetHandWidget() const { return HandWidget; }
	UTLWCardWidget* GetBoardCardWidget(TLW::EFaction Side, TLW::ELane Lane) const;

	/** 指针（屏幕坐标）落在哪个卡位上；返回空表示没落在任何卡位 */
	UTLWCardWidget* HitTestBoardCard(const FVector2D& ScreenPosition, TLW::EFaction& OutSide, TLW::ELane& OutLane) const;

	/** 指针是否落在棋盘区域内（无目标卡「拖到棋盘松手即生效」用） */
	bool IsPointerOverBoard(const FVector2D& ScreenPosition) const { TLW::EFaction Side; TLW::ELane Lane; return HitTestBoardCard(ScreenPosition, Side, Lane) != nullptr; }

	/** 诊断用：打印六个卡位的绝对矩形与指针是否命中 */
	void LogBoardCardRects(const FVector2D& ScreenPosition) const;

	/** 落点高亮：bValid 决定颜色；传空的 Side 表示清除 */
	void HighlightDropTarget(bool bHasTarget, TLW::EFaction Side, TLW::ELane Lane, bool bValid);

	/** 箭头层：开始 / 更新 / 结束 */
	void BeginAim(const FVector2D& FromScreenPosition);
	void UpdateAim(const FVector2D& ToScreenPosition, bool bValid);
	void EndAim();
	UTLWAimLayer* GetAimLayer() const { return AimLayer; }

	/** ——— 回合演出（事件队列 + 定时器） ——— */

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWTurnSequenceFinished OnTurnSequenceFinished;

	/** 把一次「结束回合」的完整记录排成事件队列并开始播放 */
	void PlayTurnSequence(const TLW::FTLWTurnSequence& Sequence);

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	bool IsPlayingSequence() const { return SequenceEvents.IsValidIndex(SequenceCursor); }

	/** 播放倍速 1…3（1 倍速 = 基准时长） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetSequenceSpeed(float InSpeed);

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	float GetSequenceSpeed() const { return PlaybackSpeed; }

	/** 清空战报（换对手时调用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ClearTurnLog();

	/** 往战报里加一行：bPlayerAction 决定颜色（我方淡绿 / 敌方淡红） */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void AddReportLine(const FText& Line, bool bPlayerAction);

	UTLWActionButtonWidget* GetEndTurnButton() const { return EndTurnButtonWidget; }
	UTLWPileButtonWidget* GetDeckButton() const { return DeckButtonWidget; }
	UTLWPileButtonWidget* GetDiscardButton() const { return DiscardButtonWidget; }
	UTLWActionButtonWidget* GetPauseButton() const { return PauseButtonWidget; }
	UTLWPileScreenWidget* GetPileScreen() const { return PileScreenWidget; }
	UTLWPauseMenuWidget* GetPauseMenu() const { return PauseMenuWidget; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 运行时的回合日志面板（WBP 里没有 TurnLogScroll/TurnLogList 时自己搭） */
	void EnsureTurnLog();

	void AppendLogLine(const FText& Line, const FLinearColor& Color = FLinearColor::White);
	void SpawnDamagePopup(TLW::EFaction Side, TLW::ELane Lane, int32 Amount);
	void ApplySequenceEvent(int32 Index);
	void StartNextSequenceEvent();
	float BaseDurationFor(int32 Index) const;
	void EnsureSpeedButton();

	/** 刻度值 → 秤条百分比 */
	float ScaleNormalizedFor(int32 Value) const;

	UFUNCTION()
	void HandleSpeedButtonClicked();

	/** WBP_Battle 里由美术建的战报滚动框（没有就用运行时兜底） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UScrollBox> ReportBox;

	/** WBP_Battle 里的倍速按钮实例（WBP_SpeedButton） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<class UTLWSpeedButtonWidget> SpeedButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UScrollBox> TurnLogScroll;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UVerticalBox> TurnLogList;

private:
	enum class ESeqEventKind : uint8
	{
		PlayerAttack,
		OpponentPlay,
		OpponentAttack,
		TurnSwitch,
	};



	struct FSeqEvent
	{
		ESeqEventKind Kind = ESeqEventKind::TurnSwitch;
		TLW::EFaction Side = TLW::EFaction::Player;
		TLW::ELane Lane = TLW::ELane::Left;
		int32 Damage = 0;
		int32 ScalePush = 0;
		bool bVictimDied = false;
		FName CardId;
		FText Text;

		// 受击方这一击之后的状态（立刻刷新卡面用）
		int32 VictimHealthAfter = 0;
		int32 VictimShieldAfter = 0;

		/** 推秤之后的真实读数 */
		int32 ScaleValueAfter = 0;

		/** 这一击之后攻方还剩几次攻击（立刻刷新 ●） */
		int32 AttackerDotsAfter = 0;

		/** 回到玩家回合时，三格各显示几个 ●（-1 表示这次事件不改） */
		TArray<int32> PlayerDotsAfter;

		// 对手出牌：召唤牌摆在场上需要的样子
		bool bIsMinion = false;
		FText CardName;
		int32 Cost = 0;
		int32 Attack = 0;
		int32 Health = 0;
		int32 Shield = 0;
		FText Description;
	};

	struct FDamagePopup
	{
		TObjectPtr<class UTextBlock> Text;
		FVector2D Origin = FVector2D::ZeroVector;
		float Life = 0.0f;
		float Duration = 0.6f;
	};

	TArray<FSeqEvent> SequenceEvents;
	int32 SequenceCursor = INDEX_NONE;
	float SequenceTimer = 0.0f;
	float PlaybackSpeed = 1.0f;
	TArray<FDamagePopup> DamagePopups;
	float ScaleTargetPercent = -1.0f;
	/** 没有 WBP 按钮时的运行时兜底 */
	TObjectPtr<class UButton> RuntimeSpeedButton;
	TObjectPtr<class UTextBlock> SpeedLabel;

protected:
	/** 创建箭头层并挂到最上层 */
	void EnsureAimLayer();

	UBorder* GetSlotBorder(TLW::EFaction Side, TLW::ELane Lane) const;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> ScaleValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UProgressBar> ScaleBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> OpponentName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> OpponentRules;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> DeckInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> Lamps;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> EnergyInfo;


	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Enemy_Left;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Enemy_Middle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Enemy_Right;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Player_Left;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Player_Middle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> CardView_Player_Right;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWHandWidget> HandWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UCanvasPanel> RootCanvas;

	/** 六个卡位的底框：拖拽时用它做落点反馈 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Enemy_Left;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Enemy_Middle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Enemy_Right;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Player_Left;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Player_Middle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UBorder> Slot_Player_Right;

	/** 运行时创建的箭头层（挂在 RootCanvas 最上层） */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	TObjectPtr<UTLWAimLayer> AimLayer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> HandCardView0;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> HandCardView1;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> HandCardView2;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> HandCardView3;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWCardWidget> HandCardView4;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWActionButtonWidget> EndTurnButtonWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWPileButtonWidget> DeckButtonWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWPileButtonWidget> DiscardButtonWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWActionButtonWidget> PauseButtonWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWPileScreenWidget> PileScreenWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTLWPauseMenuWidget> PauseMenuWidget;
};
