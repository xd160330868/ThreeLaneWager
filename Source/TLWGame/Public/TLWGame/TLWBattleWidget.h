#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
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
	void SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description);

	/** 过渡用：旧固定 5 格手牌（HandWidget 就位后不再使用） */
	void SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description);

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

	UTLWActionButtonWidget* GetEndTurnButton() const { return EndTurnButtonWidget; }
	UTLWPileButtonWidget* GetDeckButton() const { return DeckButtonWidget; }
	UTLWPileButtonWidget* GetDiscardButton() const { return DiscardButtonWidget; }
	UTLWActionButtonWidget* GetPauseButton() const { return PauseButtonWidget; }
	UTLWPileScreenWidget* GetPileScreen() const { return PileScreenWidget; }
	UTLWPauseMenuWidget* GetPauseMenu() const { return PauseMenuWidget; }

protected:
	virtual void NativeConstruct() override;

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
