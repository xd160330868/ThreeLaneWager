#include "TLWGame/TLWBattleWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "TLWGame/TLWActionButtonWidget.h"
#include "TLWGame/TLWCardWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "TLWGame/TLWAimLayer.h"
#include "TLWGame/TLWHandWidget.h"
#include "TLWGame/TLWSpeedButtonWidget.h"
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

	// 倍速按钮与战报一开局就绪：玩家在自己回合点倍速也要生效，不能等第一次演出
	EnsureSpeedButton();
	EnsureTurnLog();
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

bool UTLWBattleWidget::IsPointerOverBoard(const FVector2D& ScreenPosition) const
{
	// 以棋盘容器（BoardRow）的范围为准：无目标卡只要落在这一块就生效
	if (BoardRow != nullptr && BoardRow->GetCachedWidget().IsValid())
	{
		return BoardRow->GetCachedGeometry().IsUnderLocation(ScreenPosition);
	}

	// 没绑 BoardRow 时退回旧的「落在某个卡位上」判定
	TLW::EFaction Side;
	TLW::ELane Lane;
	return HitTestBoardCard(ScreenPosition, Side, Lane) != nullptr;
}

void UTLWBattleWidget::SetEndTurnLabel(int32 TurnNumber)
{
	if (UTLWActionButtonWidget* EndTurn = EndTurnButtonWidget)
	{
		EndTurn->SetLabel(FText::FromString(FString::Printf(TEXT("结束第 %d 回合"), FMath::Max(1, TurnNumber))));
	}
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
			// 拖拽提示现在对比度更高：原来的绿在卡面上几乎看不出来
			const FLinearColor ValidColor(0.15f, 1.0f, 0.35f, 1.0f);
			const FLinearColor InvalidColor(1.0f, 0.20f, 0.20f, 1.0f);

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

void UTLWBattleWidget::EnsureTurnLog()
{
	// 已经有战报列表就直接用
	if (TurnLogList != nullptr)
	{
		return;
	}

	// 1) 优先用美术在 WBP_Battle 里建的 ReportBox
	UScrollBox* Scroll = ReportBox != nullptr ? ReportBox.Get() : TurnLogScroll.Get();

	// 2) 没有才运行时自建（放右侧）
	if (Scroll == nullptr)
	{
		if (RootCanvas == nullptr)
		{
			return;
		}

		UVerticalBox* Host = NewObject<UVerticalBox>(RootCanvas);
		RootCanvas->AddChild(Host);
		if (UCanvasPanelSlot* HostSlot = Cast<UCanvasPanelSlot>(Host->Slot))
		{
			// 点锚点贴在右上角：Offsets 的 Right/Bottom 是「宽/高」，不是边距
			HostSlot->SetAnchors(FAnchors(1.0f, 0.0f));
			HostSlot->SetAlignment(FVector2D(1.0f, 0.0f));
			HostSlot->SetOffsets(FMargin(-24.0f, 120.0f, 420.0f, 520.0f));
			HostSlot->SetZOrder(500);
		}

		Scroll = NewObject<UScrollBox>(Host);
		Host->AddChildToVerticalBox(Scroll);
	}

	TurnLogScroll = Scroll;
	TurnLogList = NewObject<UVerticalBox>(Scroll);
	Scroll->AddChild(TurnLogList);
}

void UTLWBattleWidget::ClearTurnLog()
{
	if (TurnLogList != nullptr)
	{
		TurnLogList->ClearChildren();
	}
}

void UTLWBattleWidget::AddReportLine(const FText& Line, bool bPlayerAction)
{
	// 我方淡绿、敌方淡红
	const FLinearColor Color = bPlayerAction
		? FLinearColor(0.62f, 1.0f, 0.62f, 1.0f)
		: FLinearColor(1.0f, 0.58f, 0.58f, 1.0f);
	AppendLogLine(Line, Color);
}

void UTLWBattleWidget::AppendLogLine(const FText& Line, const FLinearColor& Color)
{
	EnsureTurnLog();
	if (TurnLogList == nullptr)
	{
		return;
	}

	UTextBlock* Block = NewObject<UTextBlock>(TurnLogList);
	Block->SetText(Line);
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = 16;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetAutoWrapText(true);
	if (UVerticalBoxSlot* LineSlot = TurnLogList->AddChildToVerticalBox(Block))
	{
		LineSlot->SetPadding(FMargin(4.0f, 2.0f));
	}

	// 只留最近 60 行，避免越堆越多
	const int32 MaxLines = 60;
	while (TurnLogList->GetChildrenCount() > MaxLines)
	{
		TurnLogList->RemoveChildAt(0);
	}
	if (TurnLogScroll != nullptr)
	{
		TurnLogScroll->ScrollToEnd();
	}
}

void UTLWBattleWidget::EnsureSpeedButton()
{
	// 1) 用 WBP_Battle 里放好的 WBP_SpeedButton
	if (SpeedButton != nullptr)
	{
		SpeedButton->EnsureWired();
		SpeedButton->OnSpeedClicked.RemoveDynamic(this, &UTLWBattleWidget::HandleSpeedButtonClicked);
		SpeedButton->OnSpeedClicked.AddDynamic(this, &UTLWBattleWidget::HandleSpeedButtonClicked);
		SpeedButton->SetSpeedText(FText::FromString(FString::Printf(TEXT("%.0fx"), PlaybackSpeed)));
		return;
	}

	// 2) WBP_Battle 里没放实例时：直接加载 WBP_SpeedButton 自己建一个（右上角）
	if (RootCanvas != nullptr)
	{
		UClass* SpeedClass = LoadClass<UTLWSpeedButtonWidget>(nullptr, TEXT("/Game/UI/WBP_SpeedButton.WBP_SpeedButton_C"));
		if (SpeedClass == nullptr)
		{
			SpeedClass = UTLWSpeedButtonWidget::StaticClass();
		}

		if (UTLWSpeedButtonWidget* Widget = CreateWidget<UTLWSpeedButtonWidget>(this, SpeedClass))
		{
			if (UCanvasPanelSlot* WidgetSlot = RootCanvas->AddChildToCanvas(Widget))
			{
				WidgetSlot->SetAnchors(FAnchors(1.0f, 0.0f));
				WidgetSlot->SetAlignment(FVector2D(1.0f, 0.0f));
				WidgetSlot->SetOffsets(FMargin(-24.0f, 36.0f, 110.0f, 44.0f));
				WidgetSlot->SetZOrder(900);
			}
			SpeedButton = Widget;
			SpeedButton->EnsureWired();
			SpeedButton->OnSpeedClicked.AddDynamic(this, &UTLWBattleWidget::HandleSpeedButtonClicked);
			SpeedButton->SetSpeedText(FText::FromString(FString::Printf(TEXT("%.0fx"), PlaybackSpeed)));
			return;
		}
	}

	// 3) 最后兜底：一个纯 UButton
	if (RuntimeSpeedButton != nullptr || RootCanvas == nullptr)
	{
		return;
	}

	RuntimeSpeedButton = NewObject<UButton>(RootCanvas);
	if (UCanvasPanelSlot* ButtonSlot = RootCanvas->AddChildToCanvas(RuntimeSpeedButton))
	{
		ButtonSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		ButtonSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		ButtonSlot->SetOffsets(FMargin(-230.0f, 130.0f, 100.0f, 44.0f));
		ButtonSlot->SetZOrder(900);
	}

	SpeedLabel = NewObject<UTextBlock>(RuntimeSpeedButton);
	FSlateFontInfo Font = SpeedLabel->GetFont();
	Font.Size = 18;
	SpeedLabel->SetFont(Font);
	SpeedLabel->SetJustification(ETextJustify::Center);
	SpeedLabel->SetText(FText::FromString(TEXT("1x")));
	RuntimeSpeedButton->AddChild(SpeedLabel);

	RuntimeSpeedButton->OnClicked.AddDynamic(this, &UTLWBattleWidget::HandleSpeedButtonClicked);
}

void UTLWBattleWidget::HandleSpeedButtonClicked()
{
	UE_LOG(LogTemp, Display, TEXT("TLW 倍速：战斗界面收到点击，当前 %.0fx"), PlaybackSpeed);
	// 1x → 2x → 3x → 1x
	const float Next = (PlaybackSpeed < 1.5f) ? 2.0f : ((PlaybackSpeed < 2.5f) ? 3.0f : 1.0f);
	SetSequenceSpeed(Next);
}

void UTLWBattleWidget::CancelSequence()
{
	SequenceEvents.Reset();
	SequenceCursor = INDEX_NONE;
	SequenceTimer = 0.0f;
}

void UTLWBattleWidget::SetSequenceSpeed(float InSpeed)
{
	const float PreviousSpeed = PlaybackSpeed;
	PlaybackSpeed = FMath::Clamp(InSpeed, 1.0f, 3.0f);

	// 正在播的那一段也要跟着变速，否则中途切换要等这一段走完才生效
	if (SequenceEvents.IsValidIndex(SequenceCursor) && SequenceTimer > 0.0f && PreviousSpeed > 0.0f)
	{
		SequenceTimer *= PreviousSpeed / PlaybackSpeed;
	}

	const FText SpeedText = FText::FromString(FString::Printf(TEXT("%.0fx"), PlaybackSpeed));
	if (SpeedButton != nullptr)
	{
		SpeedButton->SetSpeedText(SpeedText);
	}
	if (SpeedLabel != nullptr)
	{
		SpeedLabel->SetText(SpeedText);
	}
}

float UTLWBattleWidget::BaseDurationFor(int32 Index) const
{
	if (!SequenceEvents.IsValidIndex(Index))
	{
		return 0.0f;
	}

	switch (SequenceEvents[Index].Kind)
	{
	case ESeqEventKind::PlayerAttack:
	case ESeqEventKind::OpponentAttack:
		return 0.55f;
	case ESeqEventKind::OpponentPlay:
		return 0.65f;
	case ESeqEventKind::TurnSwitch:
	default:
		return 0.45f;
	}
}

void UTLWBattleWidget::SpawnDamagePopup(TLW::EFaction Side, TLW::ELane Lane, int32 Amount)
{
	UTLWCardWidget* Victim = GetBoardCardWidget(Side, Lane);
	if (Victim == nullptr || RootCanvas == nullptr)
	{
		return;
	}

	UTextBlock* Popup = NewObject<UTextBlock>(RootCanvas);
	Popup->SetText(FText::FromString(FString::Printf(TEXT("-%d"), Amount)));
	FSlateFontInfo Font = Popup->GetFont();
	Font.Size = 44;
	Popup->SetFont(Font);
	Popup->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.15f, 1.0f)));

	const FVector2D CardAbsolute = Victim->GetCachedGeometry().GetAbsolutePosition();
	const FVector2D CanvasAbsolute = RootCanvas->GetCachedGeometry().GetAbsolutePosition();
	const FVector2D Local = CardAbsolute - CanvasAbsolute;
	if (UCanvasPanelSlot* PopupSlot = RootCanvas->AddChildToCanvas(Popup))
	{
		PopupSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		PopupSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		PopupSlot->SetOffsets(FMargin(Local.X + 70.0f, Local.Y + 40.0f, 0.0f, 0.0f));
		PopupSlot->SetAutoSize(true);
		PopupSlot->SetZOrder(950);
	}

	FDamagePopup State;
	State.Text = Popup;
	State.Origin = FVector2D(Local.X + 70.0f, Local.Y + 40.0f);
	DamagePopups.Add(State);
}

float UTLWBattleWidget::ScaleNormalizedFor(int32 Value) const
{
	return (Value - TLW::Rules::ScaleMin) / static_cast<float>(TLW::Rules::ScaleMax - TLW::Rules::ScaleMin);
}

void UTLWBattleWidget::ApplySequenceEvent(int32 Index)
{
	if (!SequenceEvents.IsValidIndex(Index))
	{
		return;
	}

	const FSeqEvent& Event = SequenceEvents[Index];
	switch (Event.Kind)
	{
	case ESeqEventKind::PlayerAttack:
	case ESeqEventKind::OpponentAttack:
	{
		if (UTLWCardWidget* Attacker = GetBoardCardWidget(Event.Side, Event.Lane))
		{
			// 玩家在下排朝上冲，对手在上排朝下冲
			const FVector2D Direction(0.0f, Event.Side == TLW::EFaction::Player ? -1.0f : 1.0f);
			Attacker->PlayLungeTowards(Direction);

			// 打完之后立刻刷新「还能攻击几次」的 ●（不等整轮结束）
			Attacker->SetAttackCount(Event.AttackerDotsAfter);
		}

		const TLW::EFaction VictimSide = (Event.Side == TLW::EFaction::Player) ? TLW::EFaction::Opponent : TLW::EFaction::Player;
		if (Event.Damage > 0)
		{
			UTLWCardWidget* Victim = GetBoardCardWidget(VictimSide, Event.Lane);
			if (Victim != nullptr)
			{
				Victim->PlayHitFlash();
			}

			// 先把飘字摆好（它要读受击卡当前的位置），再改卡面状态
			SpawnDamagePopup(VictimSide, Event.Lane, Event.Damage);

			if (Victim != nullptr)
			{
				if (Event.bVictimDied)
				{
					// 当场死亡：立刻离场，不能等到整轮结算完——否则对手同位置再召唤一张会造成「场上毫无变化」
					Victim->SetEmpty();
				}
				else
				{
					// 没打死：生命 / 护盾立刻变成这一击之后的值
					Victim->SetStats(Victim->GetDisplayAttack(), Event.VictimHealthAfter, Event.VictimShieldAfter);
				}
			}
		}
		AddReportLine(Event.Text, Event.Side == TLW::EFaction::Player);

		if (Event.ScalePush > 0)
		{
			// 读数用规则层给的真实值；只有秤条做插值动画
			SetScale(Event.ScaleValueAfter, ScaleNormalizedFor(Event.ScaleValueAfter));
			ScaleTargetPercent = ScaleNormalizedFor(Event.ScaleValueAfter);
		}
		break;
	}

	case ESeqEventKind::OpponentPlay:
	{
		AddReportLine(Event.Text, false);

		// 召唤的随从立刻出现在对面那一路，否则玩家会以为「什么都没发生」
		if (Event.bIsMinion)
		{
			if (UTLWCardWidget* SlotCard = GetBoardCardWidget(TLW::EFaction::Opponent, Event.Lane))
			{
				SlotCard->SetCardData(Event.CardName, Event.Cost, Event.Attack, Event.Health, Event.Shield, Event.Description, Event.bIsMinion);
				// 入场动画：从敌方方向（屏幕正上方）一小段距离处滑进这个槽位
				SlotCard->PlaySummonSlideIn(FVector2D(0.0f, -140.0f), 0.38f);
			}
		}
		break;
	}

	case ESeqEventKind::TurnSwitch:
	{
		// 回到玩家回合：把每格的 ● 按新回合的真实可攻击次数点亮
		for (int32 LaneIndex = 0; LaneIndex < Event.PlayerDotsAfter.Num() && LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			if (UTLWCardWidget* Card = GetBoardCardWidget(TLW::EFaction::Player, static_cast<TLW::ELane>(LaneIndex)))
			{
				Card->SetAttackCount(Event.PlayerDotsAfter[LaneIndex]);
			}
		}
		break;
	}
	}
}

void UTLWBattleWidget::PlayTurnSequence(const TLW::FTLWTurnSequence& Sequence)
{
	SequenceEvents.Reset();
	SequenceCursor = INDEX_NONE;
	SequenceTimer = 0.0f;

	auto LaneText = [](TLW::ELane Lane)
	{
		switch (Lane)
		{
		case TLW::ELane::Left: return FText::FromString(TEXT("左路"));
		case TLW::ELane::Middle: return FText::FromString(TEXT("中路"));
		default: return FText::FromString(TEXT("右路"));
		}
	};

	// 1) 玩家攻击
	for (const TLW::FAttackStep& Step : Sequence.PlayerAttack.Steps)
	{
		FSeqEvent Event;
		Event.Kind = ESeqEventKind::PlayerAttack;
		Event.Side = Step.AttackerSide;
		Event.Lane = Step.Lane;
		Event.Damage = Step.Damage;
		Event.ScalePush = Step.ScalePush;
		Event.bVictimDied = Step.bVictimDied;
		Event.CardId = Step.AttackerCardId;
		Event.VictimHealthAfter = Step.VictimHealthAfter;
		Event.VictimShieldAfter = Step.VictimShieldAfter;
		Event.ScaleValueAfter = Step.ScaleValueAfter;
		Event.AttackerDotsAfter = Step.AttackerAttacksRemainingAfter;

		const UTLWCardWidget* AttackerWidget = GetBoardCardWidget(Step.AttackerSide, Step.Lane);
		const FText AttackerName = (AttackerWidget != nullptr) ? AttackerWidget->GetDisplayName() : FText::FromName(Step.AttackerCardId);
		if (Step.VictimCardId.IsNone())
		{
			Event.Text = FText::FromString(FString::Printf(TEXT("%s 攻击%s（空路，推秤 %d）"),
				*AttackerName.ToString(), *LaneText(Step.Lane).ToString(), Step.ScalePush));
		}
		else
		{
			const UTLWCardWidget* VictimWidget = GetBoardCardWidget(TLW::OppositeFaction(Step.AttackerSide), Step.Lane);
			const FText VictimName = (VictimWidget != nullptr) ? VictimWidget->GetDisplayName() : FText::FromName(Step.VictimCardId);
			Event.Text = FText::FromString(FString::Printf(TEXT("%s 攻击%s的 %s：%d 伤害%s%s"),
				*AttackerName.ToString(), *LaneText(Step.Lane).ToString(), *VictimName.ToString(), Step.Damage,
				Step.bVictimDied ? TEXT("，阵亡") : TEXT(""),
				Step.ScalePush > 0 ? *FString::Printf(TEXT("，溢出推秤 %d"), Step.ScalePush) : TEXT("")));
		}
		SequenceEvents.Add(Event);
	}

	// 2) 对手出牌
	for (const TLW::FTLWOpponentPlay& Play : Sequence.OpponentPlays)
	{
		FSeqEvent Event;
		Event.Kind = ESeqEventKind::OpponentPlay;
		Event.Side = TLW::EFaction::Opponent;
		Event.Lane = Play.Lane;
		Event.CardId = Play.CardId;
		Event.bIsMinion = Play.bWasMinion;
		Event.CardName = Play.DisplayName;
		Event.Cost = Play.Cost;
		Event.Attack = Play.Attack;
		Event.Health = Play.Health;
		Event.Shield = Play.Shield;
		Event.Description = Play.Description;
		Event.Text = FText::FromString(FString::Printf(TEXT("对手打出 %s 到%s（费用 %d）"),
			*Play.DisplayName.ToString(), *LaneText(Play.Lane).ToString(), Play.Cost));
		SequenceEvents.Add(Event);
	}

	// 3) 对手攻击
	for (const TLW::FAttackStep& Step : Sequence.OpponentAttack.Steps)
	{
		FSeqEvent Event;
		Event.Kind = ESeqEventKind::OpponentAttack;
		Event.Side = Step.AttackerSide;
		Event.Lane = Step.Lane;
		Event.Damage = Step.Damage;
		Event.ScalePush = Step.ScalePush;
		Event.bVictimDied = Step.bVictimDied;
		Event.CardId = Step.AttackerCardId;
		Event.VictimHealthAfter = Step.VictimHealthAfter;
		Event.VictimShieldAfter = Step.VictimShieldAfter;
		Event.ScaleValueAfter = Step.ScaleValueAfter;
		Event.AttackerDotsAfter = Step.AttackerAttacksRemainingAfter;

		const UTLWCardWidget* AttackerWidget = GetBoardCardWidget(Step.AttackerSide, Step.Lane);
		const FText AttackerName = (AttackerWidget != nullptr) ? AttackerWidget->GetDisplayName() : FText::FromName(Step.AttackerCardId);
		if (Step.VictimCardId.IsNone())
		{
			Event.Text = FText::FromString(FString::Printf(TEXT("%s 攻击%s（空路，推秤 %d）"),
				*AttackerName.ToString(), *LaneText(Step.Lane).ToString(), Step.ScalePush));
		}
		else
		{
			const UTLWCardWidget* VictimWidget = GetBoardCardWidget(TLW::OppositeFaction(Step.AttackerSide), Step.Lane);
			const FText VictimName = (VictimWidget != nullptr) ? VictimWidget->GetDisplayName() : FText::FromName(Step.VictimCardId);
			Event.Text = FText::FromString(FString::Printf(TEXT("%s 攻击%s的 %s：%d 伤害%s%s"),
				*AttackerName.ToString(), *LaneText(Step.Lane).ToString(), *VictimName.ToString(), Step.Damage,
				Step.bVictimDied ? TEXT("，阵亡") : TEXT(""),
				Step.ScalePush > 0 ? *FString::Printf(TEXT("，溢出推秤 %d"), Step.ScalePush) : TEXT("")));
		}
		SequenceEvents.Add(Event);
	}

	// 4) 回到玩家回合
	{
		FSeqEvent Event;
		Event.Kind = ESeqEventKind::TurnSwitch;
		Event.PlayerDotsAfter = Sequence.PlayerAttackDotsAfter;
		Event.Text = FText::FromString(FString::Printf(TEXT("你的回合：抽 %d 张，能量 %d"),
			Sequence.PlayerDrawnCards, Sequence.PlayerEnergyAfter));
		SequenceEvents.Add(Event);
	}

	EnsureTurnLog();
	EnsureSpeedButton();

	if (SequenceEvents.Num() == 0)
	{
		OnTurnSequenceFinished.Broadcast();
		return;
	}

	SequenceCursor = 0;
	ApplySequenceEvent(SequenceCursor);
	SequenceTimer = BaseDurationFor(SequenceCursor) / PlaybackSpeed;
}

void UTLWBattleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 秤条插值（推秤时不要瞬移）
	if (ScaleBar != nullptr && ScaleTargetPercent >= 0.0f)
	{
		const float Next = FMath::FInterpTo(ScaleBar->GetPercent(), ScaleTargetPercent, InDeltaTime, 9.0f);
		ScaleBar->SetPercent(Next);
		if (FMath::IsNearlyEqual(Next, ScaleTargetPercent, 0.002f))
		{
			ScaleBar->SetPercent(ScaleTargetPercent);
			ScaleTargetPercent = -1.0f;
		}
	}

	// 伤害飘字：上浮 + 淡出
	for (int32 Index = DamagePopups.Num() - 1; Index >= 0; --Index)
	{
		FDamagePopup& Popup = DamagePopups[Index];
		Popup.Life += InDeltaTime;
		const float Alpha = FMath::Clamp(Popup.Life / Popup.Duration, 0.0f, 1.0f);
		if (Popup.Text != nullptr)
		{
			if (UCanvasPanelSlot* PopupSlot = Cast<UCanvasPanelSlot>(Popup.Text->Slot))
			{
				PopupSlot->SetPosition(Popup.Origin + FVector2D(0.0f, -60.0f * Alpha));
			}
			Popup.Text->SetRenderOpacity(1.0f - Alpha);
		}
		if (Popup.Life >= Popup.Duration)
		{
			if (Popup.Text != nullptr)
			{
				Popup.Text->RemoveFromParent();
			}
			DamagePopups.RemoveAt(Index);
		}
	}

	// 事件队列推进
	if (SequenceEvents.IsValidIndex(SequenceCursor))
	{
		SequenceTimer -= InDeltaTime;
		if (SequenceTimer <= 0.0f)
		{
			++SequenceCursor;
			if (SequenceEvents.IsValidIndex(SequenceCursor))
			{
				ApplySequenceEvent(SequenceCursor);
				SequenceTimer = BaseDurationFor(SequenceCursor) / PlaybackSpeed;
			}
			else
			{
				SequenceCursor = INDEX_NONE;
				OnTurnSequenceFinished.Broadcast();
			}
		}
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

void UTLWBattleWidget::SetResources(int32 Energy, int32 MaxEnergy, int32 DrawCount, int32 DiscardCount)
{
	if (EnergyInfo != nullptr) { EnergyInfo->SetText(FText::FromString(FString::Printf(TEXT("能量 %d/%d"), Energy, MaxEnergy))); }
	if (DeckButtonWidget != nullptr) { DeckButtonWidget->SetCount(DrawCount); }
	if (DiscardButtonWidget != nullptr) { DiscardButtonWidget->SetCount(DiscardCount); }
}

void UTLWBattleWidget::SetBoardCard(TLW::EFaction Side, TLW::ELane Lane, bool bEmpty, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description, bool bIsMinion, int32 RemainingAttacks, int32 MaxAttacks)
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
		View->SetCardData(Name, Cost, Attack, Health, Shield, Description, bIsMinion);
		View->SetAttackCount(RemainingAttacks, MaxAttacks);
	}
}

void UTLWBattleWidget::SetHandCard(int32 Index, bool bOccupied, const FText& Name, int32 Cost, int32 Attack, int32 Health, int32 Shield, const FText& Description, bool bIsMinion)
{
	UTLWCardWidget* View = GetHandCardWidget(Index);
	if (View == nullptr)
	{
		return;
	}

	View->CardSlotIndex = Index;
	if (bOccupied)
	{
		View->SetCardData(Name, Cost, Attack, Health, Shield, Description, bIsMinion);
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
