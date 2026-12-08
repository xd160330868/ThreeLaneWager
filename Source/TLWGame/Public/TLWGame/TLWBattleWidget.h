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

	/** 资源栏：对手牌库、剩余灯、手牌数、能量、抽牌/弃牌堆 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetResources(int32 OpponentDeckCount, int32 Lamps, int32 HandCount, int32 Energy, int32 MaxEnergy, int32 DrawCount, int32 DiscardCount);

	/** 场上一个卡位：bEmpty 时显示空态（EFaction/ELane 是纯 C++ 枚举，只能 C++ 调） */
	void SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Attack, int32 Health, int32 Shield);

	/** 手牌一张：Index 0…4；bOccupied 为假时清空 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Attack, int32 Health, int32 Shield);

	/** 取某个手牌控件的点击事件（GameMode 绑出牌逻辑用） */
	UTLWCardWidget* GetHandCardWidget(int32 Index) const;
	UTLWCardWidget* GetBoardCardWidget(TLW::EFaction Side, TLW::ELane Lane) const;

	UTLWActionButtonWidget* GetEndTurnButton() const { return EndTurnButtonWidget; }
	UTLWPileButtonWidget* GetDeckButton() const { return DeckButtonWidget; }
	UTLWPileButtonWidget* GetDiscardButton() const { return DiscardButtonWidget; }
	UTLWActionButtonWidget* GetPauseButton() const { return PauseButtonWidget; }
	UTLWPileScreenWidget* GetPileScreen() const { return PileScreenWidget; }
	UTLWPauseMenuWidget* GetPauseMenu() const { return PauseMenuWidget; }

protected:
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
	TObjectPtr<UTextBlock> HandInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> EnergyInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> PilesInfo;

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
