#include "TLWGame/TLWBattleWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "TLWGame/TLWActionButtonWidget.h"
#include "TLWGame/TLWCardWidget.h"
#include "TLWGame/TLWPauseMenuWidget.h"
#include "TLWGame/TLWPileButtonWidget.h"
#include "TLWGame/TLWPileScreenWidget.h"

namespace
{
	UTLWCardWidget* BoardCardFor(const TObjectPtr<UTLWCardWidget>* Slots, TLW::EFaction Side, TLW::ELane Lane)
	{
		// Slots 顺序：敌左/中/右、我左/中/右
		const int32 SideOffset = (Side == TLW::EFaction::Player) ? 3 : 0;
		const int32 Index = SideOffset + static_cast<int32>(Lane);
		return (Index >= 0 && Index < 6) ? Slots[Index].Get() : nullptr;
	}
}

void UTLWBattleWidget::SetScale(int32 Value, float Normalized)
{
	if (ScaleValue != nullptr)
	{
		ScaleValue->SetText(FText::AsNumber(Value));
	}
	if (ScaleBar != nullptr)
	{
		ScaleBar->SetPercent(FMath::Clamp(Normalized, 0.0f, 1.0f));
	}
}

void UTLWBattleWidget::SetOpponentInfo(const FText& Name, const FText& RulesText)
{
	if (OpponentName != nullptr) { OpponentName->SetText(Name); }
	if (OpponentRules != nullptr) { OpponentRules->SetText(RulesText); }
}

void UTLWBattleWidget::SetResources(int32 OpponentDeckCount, int32 LampsCount, int32 HandCount, int32 Energy, int32 MaxEnergy, int32 DrawCount, int32 DiscardCount)
{
	if (DeckInfo != nullptr) { DeckInfo->SetText(FText::FromString(FString::Printf(TEXT("对手牌库 %d"), OpponentDeckCount))); }
	if (Lamps != nullptr) { Lamps->SetText(FText::FromString(FString::Printf(TEXT("灯 %d"), LampsCount))); }
	if (HandInfo != nullptr) { HandInfo->SetText(FText::FromString(FString::Printf(TEXT("手牌 %d"), HandCount))); }
	if (EnergyInfo != nullptr) { EnergyInfo->SetText(FText::FromString(FString::Printf(TEXT("能量 %d/%d"), Energy, MaxEnergy))); }
	if (PilesInfo != nullptr) { PilesInfo->SetText(FText::FromString(FString::Printf(TEXT("牌库 %d / 弃牌 %d"), DrawCount, DiscardCount))); }
	if (DeckButtonWidget != nullptr) { DeckButtonWidget->SetCount(DrawCount); }
	if (DiscardButtonWidget != nullptr) { DiscardButtonWidget->SetCount(DiscardCount); }
}

void UTLWBattleWidget::SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Attack, int32 Health, int32 Shield)
{
	const TObjectPtr<UTLWCardWidget> BoardSlots[6] = {
		CardView_Enemy_Left, CardView_Enemy_Middle, CardView_Enemy_Right,
		CardView_Player_Left, CardView_Player_Middle, CardView_Player_Right };

	UTLWCardWidget* View = BoardCardFor(BoardSlots, Side, Lane);
	if (View == nullptr)
	{
		return;
	}

	if (bEmpty)
	{
		View->SetEmpty();
	}
	else
	{
		View->SetCardData(Name, Attack, Health, Shield);
	}
}

void UTLWBattleWidget::SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Attack, int32 Health, int32 Shield)
{
	UTLWCardWidget* View = GetHandCardWidget(Index);
	if (View == nullptr)
	{
		return;
	}

	View->CardSlotIndex = Index;
	if (bOccupied)
	{
		View->SetCardData(Name, Attack, Health, Shield);
	}
	else
	{
		View->SetEmpty();
	}
}

UTLWCardWidget* UTLWBattleWidget::GetHandCardWidget(int32 Index) const
{
	switch (Index)
	{
	case 0: return HandCardView0;
	case 1: return HandCardView1;
	case 2: return HandCardView2;
	case 3: return HandCardView3;
	case 4: return HandCardView4;
	default: return nullptr;
	}
}

UTLWCardWidget* UTLWBattleWidget::GetBoardCardWidget(TLW::EFaction Side, TLW::ELane Lane) const
{
	const TObjectPtr<UTLWCardWidget> BoardSlots[6] = {
		CardView_Enemy_Left, CardView_Enemy_Middle, CardView_Enemy_Right,
		CardView_Player_Left, CardView_Player_Middle, CardView_Player_Right };
	return BoardCardFor(BoardSlots, Side, Lane);
}
