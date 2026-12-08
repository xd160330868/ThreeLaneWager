#include "TLWGame/TLWGameModeBase.h"

#include "Engine/DataTable.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWGame/TLWActionButtonWidget.h"
#include "TLWGame/TLWCardWidget.h"
#include "TLWGame/TLWPauseMenuWidget.h"
#include "TLWGame/TLWPileButtonWidget.h"
#include "TLWGame/TLWPileScreenWidget.h"
#include "TLWGame/TLWUiTargeting.h"
#include "TLWRules/TLWMatch.h"

namespace
{
	const TCHAR* CardsPath = TEXT("/Game/Data/DT_Cards.DT_Cards");
	const TCHAR* OpponentsPath = TEXT("/Game/Data/DT_Opponents.DT_Opponents");
	const TCHAR* RewardsPath = TEXT("/Game/Data/DT_Rewards.DT_Rewards");

	FText CardLine(const TLW::FCardInstance& Card)
	{
		return FText::FromString(FString::Printf(TEXT("%s  %d/%d/%d"),
			*Card.Definition.DisplayName.ToString(), Card.GetAttack(), Card.GetHealth(), Card.GetShield()));
	}

	FText DefinitionLine(const TLW::FCardDefinition& Definition)
	{
		return FText::FromString(FString::Printf(TEXT("%s  %d/%d/%d"),
			*Definition.DisplayName.ToString(), Definition.Attack, Definition.Health, Definition.Shield));
	}
}

ATLWGameModeBase::ATLWGameModeBase()
{
}

void ATLWGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	if (EnsureLibraryLoaded())
	{
		StartNewRun(CurrentSeed);
	}

	ShowBattleWidget();
}

bool ATLWGameModeBase::EnsureLibraryLoaded()
{
	UDataTable* Cards = LoadObject<UDataTable>(nullptr, CardsPath);
	UDataTable* Opponents = LoadObject<UDataTable>(nullptr, OpponentsPath);
	UDataTable* Rewards = LoadObject<UDataTable>(nullptr, RewardsPath);

	if (Cards == nullptr || Opponents == nullptr || Rewards == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("TLW：/Game/Data 的三张数据表缺失（DT_Cards / DT_Opponents / DT_Rewards）"));
		return false;
	}

	Library.Initialize(Cards, Opponents, Rewards, TArray<FName>());

	if (StatsFactory.IsValid() == false && GetWorld() != nullptr)
	{
		StatsFactory = MakeUnique<TLW::FGasStatsFactory>(GetWorld());
	}
	return true;
}

bool ATLWGameModeBase::ShowBattleWidget()
{
	if (BattleWidget != nullptr)
	{
		return true;
	}

	if (BattleWidgetClass.IsNull())
	{
		BattleWidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(TEXT("/Game/UI/WBP_Battle.WBP_Battle_C")));
	}

	UClass* WidgetClass = BattleWidgetClass.LoadSynchronous();
	if (WidgetClass == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("TLW：找不到战斗界面控件 /Game/UI/WBP_Battle"));
		return false;
	}

	BattleWidget = CreateWidget<UTLWBattleWidget>(GetWorld(), WidgetClass);
	if (BattleWidget == nullptr)
	{
		return false;
	}

	BattleWidget->AddToViewport(0);
	BindWidgetDelegates();
	RefreshUI();
	return true;
}

void ATLWGameModeBase::BindWidgetDelegates()
{
	if (BattleWidget == nullptr)
	{
		return;
	}

	if (UTLWActionButtonWidget* EndTurn = BattleWidget->GetEndTurnButton())
	{
		EndTurn->OnActionClicked.AddDynamic(this, &ATLWGameModeBase::HandleEndTurnClicked);
	}
	if (UTLWPileButtonWidget* Deck = BattleWidget->GetDeckButton())
	{
		Deck->PileKind = ETLWPileKind::DrawPile;
		Deck->OnActionClicked.AddDynamic(this, &ATLWGameModeBase::HandleDeckClicked);
	}
	if (UTLWPileButtonWidget* Discard = BattleWidget->GetDiscardButton())
	{
		Discard->PileKind = ETLWPileKind::DiscardPile;
		Discard->OnActionClicked.AddDynamic(this, &ATLWGameModeBase::HandleDiscardClicked);
	}
	if (UTLWActionButtonWidget* Pause = BattleWidget->GetPauseButton())
	{
		Pause->OnActionClicked.AddDynamic(this, &ATLWGameModeBase::HandlePauseClicked);
	}

	if (UTLWPileScreenWidget* PileScreen = BattleWidget->GetPileScreen())
	{
		PileScreen->OnClosed.AddDynamic(this, &ATLWGameModeBase::HandlePileScreenClosed);
	}
	if (UTLWPauseMenuWidget* PauseMenu = BattleWidget->GetPauseMenu())
	{
		PauseMenu->OnResume.AddDynamic(this, &ATLWGameModeBase::HandlePauseResumeClicked);
		PauseMenu->OnRestartMatch.AddDynamic(this, &ATLWGameModeBase::HandlePauseRestartClicked);
		PauseMenu->OnSaveRequested.AddDynamic(this, &ATLWGameModeBase::HandlePauseSaveClicked);
		PauseMenu->OnLoadRequested.AddDynamic(this, &ATLWGameModeBase::HandlePauseLoadClicked);
		PauseMenu->OnReturnToMainMenu.AddDynamic(this, &ATLWGameModeBase::HandlePauseMainMenuClicked);
	}

	for (int32 Index = 0; Index < TLW::Rules::HandLimit; ++Index)
	{
		if (UTLWCardWidget* Card = BattleWidget->GetHandCardWidget(Index))
		{
			Card->CardSlotIndex = Index;
			Card->OnCardClicked.AddDynamic(this, &ATLWGameModeBase::HandleHandCardClicked);
		}
	}
}

void ATLWGameModeBase::RefreshUI()
{
	if (BattleWidget == nullptr)
	{
		return;
	}

	TLW::FMatch* Match = Session.GetMatch();
	TLW::FRunState* RunState = Session.GetRunState();
	if (Match == nullptr || RunState == nullptr)
	{
		return;
	}

	TLW::FCombatState& State = Match->GetState();

	// 秤：−10…+10 归一化到 0…1
	const int32 ScaleValue = State.GetScale().GetValue();
	const float Normalized = (ScaleValue - TLW::Rules::ScaleMin) / static_cast<float>(TLW::Rules::ScaleMax - TLW::Rules::ScaleMin);
	BattleWidget->SetScale(ScaleValue, Normalized);

	if (const TLW::FOpponentProfile* Profile = Session.GetCurrentOpponent())
	{
		BattleWidget->SetOpponentInfo(Profile->DisplayName, Profile->RulesText);
	}

	const TLW::FFactionState& Player = State.GetFaction(TLW::EFaction::Player);
	const TLW::FFactionState& Opponent = State.GetFaction(TLW::EFaction::Opponent);
	BattleWidget->SetResources(
		Opponent.Deck.NumDrawPile(),
		RunState->GetLampsRemaining(),
		Player.Hand.Num(),
		Player.GetEnergy(),
		Player.GetMaxEnergy(),
		Player.Deck.NumDrawPile(),
		Player.Deck.NumDiscardPile());

	// 场上六格
	for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
	{
		const TLW::EFaction Side = (SideIndex == 0) ? TLW::EFaction::Player : TLW::EFaction::Opponent;
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			const TLW::ELane Lane = static_cast<TLW::ELane>(LaneIndex);
			const TLW::FCardInstance* Card = State.GetBoard().GetCard(Side, Lane);
			if (Card != nullptr && Card->IsAlive())
			{
				BattleWidget->SetBoardCard(Side, Lane, false, Card->Definition.DisplayName, Card->GetAttack(), Card->GetHealth(), Card->GetShield());
			}
			else
			{
				BattleWidget->SetBoardCard(Side, Lane, true, FText::GetEmpty(), 0, 0, 0);
			}
		}
	}

	// 手牌
	const TArray<TLW::FCardInstance>& Hand = Player.Hand.GetCards();
	for (int32 Index = 0; Index < TLW::Rules::HandLimit; ++Index)
	{
		if (Hand.IsValidIndex(Index))
		{
			BattleWidget->SetHandCard(Index, true, Hand[Index].Definition.DisplayName, Hand[Index].GetAttack(), Hand[Index].GetHealth(), Hand[Index].GetShield());
		}
		else
		{
			BattleWidget->SetHandCard(Index, false, FText::GetEmpty(), 0, 0, 0);
		}
	}

	if (UTLWActionButtonWidget* EndTurn = BattleWidget->GetEndTurnButton())
	{
		EndTurn->SetInteractable(!Match->IsFinished() && State.GetSideToAct() == TLW::EFaction::Player);
	}

	// 开发期证据：PIE 里能直接从日志确认数据真的灌进了界面
	UE_LOG(LogTemp, Display, TEXT("TLW UI：秤=%d 能量=%d/%d 手牌=%d 牌库=%d 弃牌=%d 对手牌库=%d 灯=%d 回合=%d"),
		ScaleValue, Player.GetEnergy(), Player.GetMaxEnergy(), Player.Hand.Num(),
		Player.Deck.NumDrawPile(), Player.Deck.NumDiscardPile(), Opponent.Deck.NumDrawPile(),
		RunState->GetLampsRemaining(), RunState->GetMatchIndex());
}

void ATLWGameModeBase::HandleEndTurnClicked()
{
	Session.EndPlayerTurn();
	if (Session.SettleMatchIfFinished())
	{
		Session.StartCurrentMatch();
	}
	RefreshUI();
}

void ATLWGameModeBase::HandleDeckClicked()
{
	OpenPileScreen(ETLWPileKind::DrawPile);
}

void ATLWGameModeBase::HandleDiscardClicked()
{
	OpenPileScreen(ETLWPileKind::DiscardPile);
}

void ATLWGameModeBase::OpenPileScreen(ETLWPileKind PileKind)
{
	if (BattleWidget == nullptr)
	{
		return;
	}
	UTLWPileScreenWidget* PileScreen = BattleWidget->GetPileScreen();
	if (PileScreen == nullptr)
	{
		return;
	}

	TArray<FText> Lines;
	CollectPileLines(PileKind, Lines);

	PileScreen->ShowPile(PileKind);
	PileScreen->ShowCards(Lines, Lines.Num());
	PileScreen->SetVisibility(ESlateVisibility::Visible);
}

void ATLWGameModeBase::CollectPileLines(ETLWPileKind PileKind, TArray<FText>& OutLines)
{
	OutLines.Reset();
	TLW::FMatch* Match = Session.GetMatch();
	if (Match == nullptr)
	{
		return;
	}

	const TLW::FCombatState& State = Match->GetState();
	const TLW::FFactionState& Player = State.GetFaction(TLW::EFaction::Player);

	switch (PileKind)
	{
	case ETLWPileKind::DrawPile:
		for (const TLW::FCardDefinition& Definition : Player.Deck.GetDrawPile())
		{
			OutLines.Add(DefinitionLine(Definition));
		}
		break;

	case ETLWPileKind::DiscardPile:
		for (const TLW::FCardDefinition& Definition : Player.Deck.GetDiscardPile())
		{
			OutLines.Add(DefinitionLine(Definition));
		}
		break;

	case ETLWPileKind::AllCards:
	default:
		for (const TLW::FCardInstance& Card : Player.Hand.GetCards())
		{
			OutLines.Add(FText::FromString(FString::Printf(TEXT("[手牌] %s"), *CardLine(Card).ToString())));
		}
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			if (const TLW::FCardInstance* Card = State.GetBoard().GetCard(TLW::EFaction::Player, static_cast<TLW::ELane>(LaneIndex)))
			{
				OutLines.Add(FText::FromString(FString::Printf(TEXT("[场上] %s"), *CardLine(*Card).ToString())));
			}
		}
		break;
	}
}

void ATLWGameModeBase::ShowPauseMenu()
{
	if (BattleWidget == nullptr)
	{
		return;
	}
	if (UTLWPauseMenuWidget* PauseMenu = BattleWidget->GetPauseMenu())
	{
		PauseMenu->SetVisibility(ESlateVisibility::Visible);
	}
}

void ATLWGameModeBase::HidePauseMenu()
{
	if (BattleWidget == nullptr)
	{
		return;
	}
	if (UTLWPauseMenuWidget* PauseMenu = BattleWidget->GetPauseMenu())
	{
		PauseMenu->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ATLWGameModeBase::TogglePauseMenu()
{
	if (IsPauseMenuVisible())
	{
		HidePauseMenu();
	}
	else
	{
		ShowPauseMenu();
	}
}

bool ATLWGameModeBase::IsPauseMenuVisible() const
{
	if (BattleWidget == nullptr)
	{
		return false;
	}
	const UTLWPauseMenuWidget* PauseMenu = BattleWidget->GetPauseMenu();
	return PauseMenu != nullptr && PauseMenu->GetVisibility() != ESlateVisibility::Collapsed;
}

void ATLWGameModeBase::HandlePauseClicked()
{
	TogglePauseMenu();
}

void ATLWGameModeBase::HandlePauseResumeClicked()
{
	HidePauseMenu();
}

void ATLWGameModeBase::HandlePauseRestartClicked()
{
	HidePauseMenu();
	Session.StartCurrentMatch();
	RefreshUI();
}

void ATLWGameModeBase::HandlePauseSaveClicked()
{
	// 存档系统还没做：先明确拒绝，避免看起来像已经存了
	UE_LOG(LogTemp, Warning, TEXT("TLW UI：存档功能尚未接入"));
}

void ATLWGameModeBase::HandlePauseLoadClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("TLW UI：读档功能尚未接入"));
}

void ATLWGameModeBase::HandlePauseMainMenuClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("TLW UI：返回主菜单尚未接入"));
}

void ATLWGameModeBase::HandlePileScreenClosed()
{
	if (BattleWidget == nullptr)
	{
		return;
	}
	if (UTLWPileScreenWidget* PileScreen = BattleWidget->GetPileScreen())
	{
		PileScreen->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ATLWGameModeBase::HandleHandCardClicked(UTLWCardWidget* Card)
{
	if (Card == nullptr)
	{
		return;
	}

	TLW::FMatch* Match = Session.GetMatch();
	if (Match == nullptr || Card->CardSlotIndex == INDEX_NONE)
	{
		return;
	}

	TLW::FCombatState& State = Match->GetState();
	const TLW::FCardInstance* Instance = State.GetFaction(TLW::EFaction::Player).Hand.GetAt(Card->CardSlotIndex);
	if (Instance == nullptr)
	{
		return;
	}

	// 还没有拖拽/点选目标：先按卡牌类型自动挑一条路（见 TLWUiTargeting）
	const int32 LaneIndex = TLW::UI::PickLaneForCard(State, TLW::EFaction::Player, *Instance);
	if (LaneIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Verbose, TEXT("TLW：这张牌当前没有合法落点"));
		return;
	}

	int32 Rejection = 0;
	PlayCard(Card->CardSlotIndex, LaneIndex, Rejection);
	RefreshUI();
}

bool ATLWGameModeBase::StartNewRun(int32 Seed)
{
	CurrentSeed = Seed;
	if (!EnsureLibraryLoaded())
	{
		return false;
	}
	const bool bOk = Session.StartNewRun(Library, Seed, StatsFactory.Get());
	RefreshUI();
	return bOk;
}

bool ATLWGameModeBase::RestartCurrentMatch()
{
	const bool bOk = Session.StartCurrentMatch();
	RefreshUI();
	return bOk;
}

bool ATLWGameModeBase::PlayCard(int32 HandIndex, int32 LaneIndex, int32& OutRejection)
{
	if (LaneIndex < 0 || LaneIndex >= TLW::Rules::LaneCount)
	{
		OutRejection = static_cast<int32>(TLW::EPlayRejection::NoLegalTarget);
		return false;
	}

	const TLW::EPlayRejection Rejection = Session.PlayCard(HandIndex, static_cast<TLW::ELane>(LaneIndex));
	OutRejection = static_cast<int32>(Rejection);
	return Rejection == TLW::EPlayRejection::None;
}

void ATLWGameModeBase::EndPlayerTurn()
{
	HandleEndTurnClicked();
}

bool ATLWGameModeBase::AdvanceAfterMatch()
{
	if (!Session.SettleMatchIfFinished())
	{
		return false;
	}
	const bool bOk = Session.StartCurrentMatch();
	RefreshUI();
	return bOk;
}

int32 ATLWGameModeBase::GetScaleValue() const
{
	TLW::FMatch* Match = const_cast<TLW::FSession&>(Session).GetMatch();
	return (Match != nullptr) ? Match->GetState().GetScale().GetValue() : 0;
}

int32 ATLWGameModeBase::GetPlayerEnergy() const
{
	TLW::FMatch* Match = const_cast<TLW::FSession&>(Session).GetMatch();
	return (Match != nullptr) ? Match->GetState().GetFaction(TLW::EFaction::Player).GetEnergy() : 0;
}

int32 ATLWGameModeBase::GetPlayerHandSize() const
{
	TLW::FMatch* Match = const_cast<TLW::FSession&>(Session).GetMatch();
	return (Match != nullptr) ? Match->GetState().GetFaction(TLW::EFaction::Player).Hand.Num() : 0;
}

int32 ATLWGameModeBase::GetMatchIndex() const
{
	const TLW::FRunState* RunState = const_cast<TLW::FSession&>(Session).GetRunState();
	return (RunState != nullptr) ? RunState->GetMatchIndex() : 0;
}

int32 ATLWGameModeBase::GetLampsRemaining() const
{
	const TLW::FRunState* RunState = const_cast<TLW::FSession&>(Session).GetRunState();
	return (RunState != nullptr) ? RunState->GetLampsRemaining() : 0;
}

bool ATLWGameModeBase::IsMatchActive() const { return Session.IsMatchActive(); }

bool ATLWGameModeBase::IsRunOver() const { return Session.IsRunOver(); }

bool ATLWGameModeBase::IsRunCleared() const { return Session.IsRunCleared(); }

FText ATLWGameModeBase::GetOpponentName() const
{
	const TLW::FOpponentProfile* Profile = const_cast<TLW::FSession&>(Session).GetCurrentOpponent();
	return (Profile != nullptr) ? Profile->DisplayName : FText::GetEmpty();
}

FText ATLWGameModeBase::GetOpponentRulesText() const
{
	const TLW::FOpponentProfile* Profile = const_cast<TLW::FSession&>(Session).GetCurrentOpponent();
	return (Profile != nullptr) ? Profile->RulesText : FText::GetEmpty();
}

TLW::FSession& ATLWGameModeBase::GetSession()
{
	return Session;
}
