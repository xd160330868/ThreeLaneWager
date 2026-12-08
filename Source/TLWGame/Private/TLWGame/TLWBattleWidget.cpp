#include "TLWGame/TLWBattleWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "TLWGame/TLWActionButtonWidget.h"
#include "TLWGame/TLWCardWidget.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "TLWGame/TLWAimLayer.h"
#include "TLWGame/TLWHandWidget.h"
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

void UTLWBattleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureAimLayer();
}

void UTLWBattleWidget::EnsureAimLayer()
{
	if (AimLayer != nullptr || RootCanvas == nullptr)
	{
		return;
	}

	AimLayer = CreateWidget<UTLWAimLayer>(GetOwningPlayer(), UTLWAimLayer::StaticClass());
	if (AimLayer == nullptr)
	{
		return;
	}

	AimLayer->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* AimSlot = RootCanvas->AddChildToCanvas(AimLayer))
	{
		AimSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		AimSlot->SetOffsets(FMargin(0.0f));
		AimSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		AimSlot->SetZOrder(1000);
	}
}

UBorder* UTLWBattleWidget::GetSlotBorder(TLW::EFaction Side, TLW::ELane Lane) const
{
	switch (Lane)
	{
	case TLW::ELane::Left:
		return (Side == TLW::EFaction::Player) ? Slot_Player_Left : Slot_Enemy_Left;
	case TLW::ELane::Middle:
		return (Side == TLW::EFaction::Player) ? Slot_Player_Middle : Slot_Enemy_Middle;
	case TLW::ELane::Right:
		return (Side == TLW::EFaction::Player) ? Slot_Player_Right : Slot_Enemy_Right;
	default:
		return nullptr;
	}
}

UTLWCardWidget* UTLWBattleWidget::HitTestBoardCard(const FVector2D& ScreenPosition, TLW::EFaction& OutSide, TLW::ELane& OutLane) const
{
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TLW::EFaction Side = (SideIndex == 0) ? TLW::EFaction::Player : TLW::EFaction::Opponent;
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			UTLWCardWidget* Card = GetBoardCardWidget(Side, static_cast<TLW::ELane>(LaneIndex));
			if (Card != nullptr && Card->GetCachedWidget().IsValid()
				&& Card->GetCachedGeometry().IsUnderLocation(ScreenPosition))
			{
				OutSide = Side;
				OutLane = static_cast<TLW::ELane>(LaneIndex);
				return Card;
			}
		}
	}
	return nullptr;
}

void UTLWBattleWidget::LogBoardCardRects(const FVector2D& ScreenPosition) const
{
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TLW::EFaction Side = (SideIndex == 0) ? TLW::EFaction::Player : TLW::EFaction::Opponent;
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			UTLWCardWidget* Card = GetBoardCardWidget(Side, static_cast<TLW::ELane>(LaneIndex));
			if (Card == nullptr)
			{
				continue;
			}
			const FGeometry& Geo = Card->GetCachedGeometry();
			const FVector2D Pos = Geo.GetAbsolutePosition();
			const FVector2D Size = Geo.GetAbsoluteSize();
			UE_LOG(LogTemp, Verbose, TEXT("TLW UI：卡位 rect 侧=%d 路=%d pos=(%.0f,%.0f) size=(%.0f,%.0f) 指针命中=%d"),
				static_cast<int32>(Side), LaneIndex, Pos.X, Pos.Y, Size.X, Size.Y,
				Geo.IsUnderLocation(ScreenPosition) ? 1 : 0);
		}
	}
}

void UTLWBattleWidget::HighlightDropTarget(bool bHasTarget, TLW::EFaction Side, TLW::ELane Lane, bool bValid)
{
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TLW::EFaction EachSide = (SideIndex == 0) ? TLW::EFaction::Player : TLW::EFaction::Opponent;
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			const TLW::ELane EachLane = static_cast<TLW::ELane>(LaneIndex);
			UBorder* Border = GetSlotBorder(EachSide, EachLane);
			if (Border == nullptr)
			{
				continue;
			}

			const bool bThisOne = bHasTarget && EachSide == Side && EachLane == Lane;
			const FLinearColor DefaultColor(0.08f, 0.10f, 0.14f, 0.85f);
			const FLinearColor ValidColor(0.10f, 0.45f, 0.20f, 0.95f);
			const FLinearColor InvalidColor(0.50f, 0.12f, 0.12f, 0.95f);
			Border->SetBrushColor(bThisOne ? (bValid ? ValidColor : InvalidColor) : DefaultColor);
		}
	}
}

void UTLWBattleWidget::BeginAim(const FVector2D& FromScreenPosition)
{
	EnsureAimLayer();
	if (AimLayer != nullptr)
	{
		AimLayer->BeginAim(FromScreenPosition);
	}
}

void UTLWBattleWidget::UpdateAim(const FVector2D& ToScreenPosition, bool bValid)
{
	if (AimLayer != nullptr)
	{
		AimLayer->UpdateAim(ToScreenPosition, bValid);
	}
}

void UTLWBattleWidget::EndAim()
{
	if (AimLayer != nullptr)
	{
		AimLayer->EndAim();
	}
	HighlightDropTarget(false, TLW::EFaction::Player, TLW::ELane::Left, false);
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

void UTLWBattleWidget::SetResources(int32 OpponentDeckCount, int32 LampsCount, int32 Energy, int32 MaxEnergy, int32 DrawCount, int32 DiscardCount)
{
	if (DeckInfo != nullptr) { DeckInfo->SetText(FText::FromString(FString::Printf(TEXT("对手牌库 %d"), OpponentDeckCount))); }
	if (Lamps != nullptr) { Lamps->SetText(FText::FromString(FString::Printf(TEXT("灯 %d"), LampsCount))); }
	if (EnergyInfo != nullptr) { EnergyInfo->SetText(FText::FromString(FString::Printf(TEXT("能量 %d/%d"), Energy, MaxEnergy))); }
	if (DeckButtonWidget != nullptr) { DeckButtonWidget->SetCount(DrawCount); }
	if (DiscardButtonWidget != nullptr) { DiscardButtonWidget->SetCount(DiscardCount); }
}

void UTLWBattleWidget::SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description)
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
		View->SetCardData(Name, Cost, Attack, Health, Shield, Description);
	}
}

void UTLWBattleWidget::SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description)
{
	UTLWCardWidget* View = GetHandCardWidget(Index);
	if (View == nullptr)
	{
		return;
	}

	View->CardSlotIndex = Index;
	if (bOccupied)
	{
		View->SetCardData(Name, Cost, Attack, Health, Shield, Description);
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
