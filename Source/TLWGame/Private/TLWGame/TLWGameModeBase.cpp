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
#include "TLWGame/TLWHandWidget.h"
#include "TLWGame/TLWUiTargeting.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TLW_SLCodec.h"
#include "TLWContent/TLWSaveData.h"
#include "TLWRules/TLWPlayValidator.h"
#include "TLWRules/TLWMatch.h"

namespace
{
	const TCHAR* CardsPath = TEXT("/Game/Data/DT_Cards.DT_Cards");
	const TCHAR* OpponentsPath = TEXT("/Game/Data/DT_Opponents.DT_Opponents");
	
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

	// 进游戏先停在主界面：不自动开局，等玩家点「开始新游戏 / 继续游戏」
	if (EnsureLibraryLoaded())
	{
		ShowBattleWidget();
		ShowMainMenu();
	}
}

void ATLWGameModeBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UTLWSaveLoadInGameSubsystem* SaveFacade = GameInstance->GetSubsystem<UTLWSaveLoadInGameSubsystem>())
		{
			SaveFacade->UnregisterSource(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

UTLWSaveLoadInGameSubsystem* ATLWGameModeBase::GetSaveFacade() const
{
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance == nullptr)
	{
		return nullptr;
	}
	UTLWSaveLoadInGameSubsystem* Facade = GameInstance->GetSubsystem<UTLWSaveLoadInGameSubsystem>();
	if (Facade != nullptr && !bSaveSourceRegistered)
	{
		Facade->RegisterSource(const_cast<ATLWGameModeBase*>(this));
		bSaveSourceRegistered = true;
	}
	return Facade;
}

bool ATLWGameModeBase::HasSave() const
{
	return GetSaveFacade() != nullptr && GetSaveFacade()->HasSave();
}

bool ATLWGameModeBase::AutosaveNow()
{
	UTLWSaveLoadInGameSubsystem* Facade = GetSaveFacade();
	if (Facade == nullptr)
	{
		return false;
	}

	const bool bSaved = Facade->SaveNow();
	UE_LOG(LogTemp, Display, TEXT("TLW 存档：自动存档 %s"), bSaved ? TEXT("成功") : TEXT("失败"));
	return bSaved;
}

UTLWUIStackSubsystem* ATLWGameModeBase::GetUIStack() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return GameInstance != nullptr ? GameInstance->GetSubsystem<UTLWUIStackSubsystem>() : nullptr;
}

TSubclassOf<UTLWUIScreen> ATLWGameModeBase::LoadScreenClass(const TCHAR* Path) const
{
	return LoadClass<UTLWUIScreen>(nullptr, Path);
}

void ATLWGameModeBase::ShowRewardScreen()
{
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr)
	{
		return;
	}

	if (ActiveRewardScreen.IsValid())
	{
		RefreshRewardScreen();
		return;
	}

	TSubclassOf<UTLWUIScreen> ScreenClass = LoadScreenClass(TEXT("/Game/UI/WBP_Reward.WBP_Reward_C"));
	if (ScreenClass == nullptr)
	{
		ScreenClass = UTLWRewardWidget::StaticClass();
	}

	UTLWRewardWidget* Screen = Cast<UTLWRewardWidget>(Stack->PushScreen(ScreenClass, ETLWUILayer::Modal, TEXT("Reward")));
	if (Screen == nullptr)
	{
		return;
	}

	ActiveRewardScreen = Screen;
	Screen->OnItemChosen.RemoveDynamic(this, &ATLWGameModeBase::HandleRewardItemChosen);
	Screen->OnItemChosen.AddDynamic(this, &ATLWGameModeBase::HandleRewardItemChosen);
	Screen->OnContinueRequested.RemoveDynamic(this, &ATLWGameModeBase::HandleRewardContinue);
	Screen->OnContinueRequested.AddDynamic(this, &ATLWGameModeBase::HandleRewardContinue);

	RefreshRewardScreen();
	UE_LOG(LogTemp, Display, TEXT("TLW 奖励：界面显示（加牌 %d 次 / 删牌 %d 次）"),
		Session.GetAddRewardsRemaining(), Session.GetRemoveRewardsRemaining());
}

void ATLWGameModeBase::HideRewardScreen()
{
	if (UTLWUIStackSubsystem* Stack = GetUIStack())
	{
		if (UTLWRewardWidget* Screen = ActiveRewardScreen.Get())
		{
			Stack->PopScreen(Screen);
		}
	}
	ActiveRewardScreen = nullptr;
}

void ATLWGameModeBase::RefreshRewardScreen()
{
	UTLWRewardWidget* Screen = ActiveRewardScreen.Get();
	if (Screen == nullptr)
	{
		return;
	}

	FTLWRewardView View;
	View.Title = FText::FromString(TEXT("战后奖励"));

	// 按钮数量与种类来自对手数据的奖励配置；文字不带序号（同类多个按钮同名即可）
	for (int32 ItemIndex = 0; ItemIndex < Session.GetPendingRewardCount(); ++ItemIndex)
	{
		FTLWRewardItem Item;
		Item.ItemIndex = ItemIndex;
		Item.bUsed = Session.IsPendingRewardUsed(ItemIndex);
		Item.Label = FText::FromString(Session.GetPendingRewardKind(ItemIndex) == TLW::ERewardKind::AddCard
			? TEXT("卡牌奖励")
			: TEXT("删除一张牌"));
		View.Items.Add(Item);
	}

	Screen->ShowReward(View);
}

FTLWPileCardView ATLWGameModeBase::MakeRewardCardView(FName CardId) const
{
	FTLWPileCardView CardView;
	CardView.Name = FText::FromName(CardId);

	const TLW::FCardLibrary* CardLibrary = Session.GetLibrary();
	if (CardLibrary != nullptr)
	{
		if (const TLW::FCardDefinition* Definition = CardLibrary->FindCard(CardId))
		{
			CardView.Name = Definition->DisplayName;
			CardView.Cost = Definition->Cost;
			CardView.Attack = Definition->Attack;
			CardView.Health = Definition->Health;
			CardView.Shield = Definition->Shield;
			CardView.Description = Definition->RulesText;
			CardView.bIsMinion = Definition->Type == TLW::ECardType::Minion;
		}
	}
	return CardView;
}

void ATLWGameModeBase::HandleRewardItemChosen(int32 ItemIndex)
{
	if (Session.IsPendingRewardUsed(ItemIndex))
	{
		return;
	}

	if (Session.GetPendingRewardKind(ItemIndex) == TLW::ERewardKind::AddCard)
	{
		HandleRewardOpenCards(Session.GetAddOfferIndexForItem(ItemIndex));
	}
	else
	{
		HandleRewardOpenRemove();
	}
}

void ATLWGameModeBase::HandleRewardOpenCards(int32 OfferIndex)
{
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr)
	{
		return;
	}

	ActiveOfferIndex = OfferIndex;

	TSubclassOf<UTLWUIScreen> ScreenClass = LoadScreenClass(TEXT("/Game/UI/WBP_SelectReward.WBP_SelectReward_C"));
	if (ScreenClass == nullptr)
	{
		ScreenClass = UTLWSelectRewardWidget::StaticClass();
	}

	UTLWSelectRewardWidget* Screen = Cast<UTLWSelectRewardWidget>(Stack->PushScreen(ScreenClass, ETLWUILayer::Modal, TEXT("SelectReward")));
	if (Screen == nullptr)
	{
		return;
	}

	ActiveSelectScreen = Screen;
	Screen->OnCardChosen.RemoveDynamic(this, &ATLWGameModeBase::HandleSelectRewardChosen);
	Screen->OnCardChosen.AddDynamic(this, &ATLWGameModeBase::HandleSelectRewardChosen);
	Screen->OnBackRequested.RemoveDynamic(this, &ATLWGameModeBase::HandleSelectRewardBack);
	Screen->OnBackRequested.AddDynamic(this, &ATLWGameModeBase::HandleSelectRewardBack);

	TArray<FName> OfferIds;
	Session.GetAddRewardOffer(OfferIndex, OfferIds);
	TArray<FTLWPileCardView> Cards;
	for (const FName& CardId : OfferIds)
	{
		Cards.Add(MakeRewardCardView(CardId));
	}

	Screen->ShowCards(FText::FromString(FString::Printf(TEXT("选择一张新卡牌（第 %d 次奖励）"), OfferIndex + 1)), Cards);
}

void ATLWGameModeBase::HandleSelectRewardChosen(int32 ChoiceIndex)
{
	if (Session.TakeAddReward(ActiveOfferIndex, ChoiceIndex))
	{
		AutosaveNow();
	}

	ActiveOfferIndex = INDEX_NONE;
	if (UTLWUIStackSubsystem* Stack = GetUIStack())
	{
		if (UTLWSelectRewardWidget* Screen = ActiveSelectScreen.Get())
		{
			Stack->PopScreen(Screen);
		}
	}
	ActiveSelectScreen = nullptr;

	// 弹出后下面就是奖励一级界面：直接刷新它，玩家自然回到列表
	RefreshRewardScreen();
}

void ATLWGameModeBase::HandleSelectRewardBack()
{
	ActiveOfferIndex = INDEX_NONE;
	if (UTLWUIStackSubsystem* Stack = GetUIStack())
	{
		if (UTLWSelectRewardWidget* Screen = ActiveSelectScreen.Get())
		{
			Stack->PopScreen(Screen);
		}
	}
	ActiveSelectScreen = nullptr;
	RefreshRewardScreen();
}

void ATLWGameModeBase::HandleRewardOpenRemove()
{
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr)
	{
		return;
	}

	TArray<FTLWPileCardView> DeckViews;
	if (const TArray<FName>* Deck = Session.GetRunDeck())
	{
		for (const FName& CardId : *Deck)
		{
			DeckViews.Add(MakeRewardCardView(CardId));
		}
	}

	TSubclassOf<UTLWUIScreen> ScreenClass = LoadScreenClass(TEXT("/Game/UI/WBP_PileScreen.WBP_PileScreen_C"));
	if (ScreenClass == nullptr)
	{
		return;
	}

	UTLWPileScreenWidget* Screen = Cast<UTLWPileScreenWidget>(Stack->PushScreen(ScreenClass, ETLWUILayer::Modal, TEXT("PileSelect")));
	if (Screen == nullptr)
	{
		return;
	}

	ActivePileScreen = Screen;
	Screen->OnSelectionConfirmed.RemoveDynamic(this, &ATLWGameModeBase::HandleDeckSelectionConfirmed);
	Screen->OnSelectionConfirmed.AddDynamic(this, &ATLWGameModeBase::HandleDeckSelectionConfirmed);
	Screen->OnClosed.RemoveDynamic(this, &ATLWGameModeBase::HandlePileScreenClosed);
	Screen->OnClosed.AddDynamic(this, &ATLWGameModeBase::HandlePileScreenClosed);

	Screen->BeginSelectMode(1, FText::FromString(TEXT("选择一张要删除的牌")));
	Screen->ShowCards(DeckViews);
}

void ATLWGameModeBase::HandleDeckSelectionConfirmed(const TArray<int32>& SelectedIndices)
{
	// 从大到小删，避免下标错位（为多选预留）
	bool bRemovedAny = false;
	TArray<int32> Sorted = SelectedIndices;
	Sorted.Sort([](const int32& A, const int32& B) { return A > B; });
	for (int32 Index : Sorted)
	{
		bRemovedAny |= Session.TakeRemoveReward(Index);
	}

	if (bRemovedAny)
	{
		AutosaveNow();
	}

	if (UTLWUIStackSubsystem* Stack = GetUIStack())
	{
		if (UTLWPileScreenWidget* Screen = ActivePileScreen.Get())
		{
			Screen->EndSelectMode();
			Stack->PopScreen(Screen);
		}
	}
	ActivePileScreen = nullptr;

	RefreshRewardScreen();
}

void ATLWGameModeBase::HandleRewardContinue()
{
	// 领完奖励 → 进下一场（此刻才真正开下一场，并自动存档）
	HideRewardScreen();
	Session.StartCurrentMatch();
	AutosaveNow();
	RefreshUI();
}

void ATLWGameModeBase::ShowMainMenu()
{
	if (MainMenuWidget == nullptr)
	{
		// 优先用 WBP_MainMenu；没有就用运行时兜底布局（同一个 C++ 基类）
		if (MainMenuWidgetClass.IsNull())
		{
			MainMenuWidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu_C")));
		}

		UClass* WidgetClass = MainMenuWidgetClass.LoadSynchronous();
		if (WidgetClass == nullptr)
		{
			WidgetClass = UTLWMainMenuWidget::StaticClass();
		}

		MainMenuWidget = CreateWidget<UTLWMainMenuWidget>(GetWorld(), WidgetClass);
		if (MainMenuWidget != nullptr)
		{
			// 兜底布局必须在加入视口前搭好，否则 Slate 会按空控件树构建
			MainMenuWidget->EnsureDefaultLayout();
			MainMenuWidget->OnNewGameRequested.AddDynamic(this, &ATLWGameModeBase::HandleMainMenuNewGame);
			MainMenuWidget->OnContinueRequested.AddDynamic(this, &ATLWGameModeBase::HandleMainMenuContinue);
			MainMenuWidget->OnQuitRequested.AddDynamic(this, &ATLWGameModeBase::HandleMainMenuQuit);
			MainMenuWidget->AddToViewport(10);
		}
	}

	if (MainMenuWidget != nullptr)
	{
		// 主界面期间把战斗界面折叠，避免两套 UI 叠在一起
		if (BattleWidget != nullptr)
		{
			BattleWidget->SetVisibility(ESlateVisibility::Collapsed);
		}

		MainMenuWidget->SetContinueAvailable(HasSave());
		MainMenuWidget->SetVisibility(ESlateVisibility::Visible);
		UE_LOG(LogTemp, Display, TEXT("TLW 主界面：显示（可继续=%d）"), HasSave() ? 1 : 0);
	}
}

void ATLWGameModeBase::HideMainMenu()
{
	if (MainMenuWidget != nullptr)
	{
		MainMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 回到游戏：战斗界面重新可见
	if (BattleWidget != nullptr)
	{
		BattleWidget->SetVisibility(ESlateVisibility::Visible);
	}
}

void ATLWGameModeBase::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr, EQuitPreference::Quit, false);
}

void ATLWGameModeBase::HandleMainMenuNewGame()
{
	HideMainMenu();
	StartNewGame();
	RefreshUI();
}

void ATLWGameModeBase::HandleMainMenuContinue()
{
	if (ContinueGame())
	{
		HideMainMenu();
		RefreshUI();
	}
}

void ATLWGameModeBase::HandleMainMenuQuit()
{
	QuitGame();
}

bool ATLWGameModeBase::ContinueGame()
{
	UTLWSaveLoadInGameSubsystem* Facade = GetSaveFacade();
	if (Facade == nullptr)
	{
		return false;
	}

	const ETLWSaveResult Result = Facade->LoadNow();
	UE_LOG(LogTemp, Display, TEXT("TLW 存档：继续游戏 结果=%d"), static_cast<int32>(Result));
	if (Result != ETLWSaveResult::Success)
	{
		return false;
	}

	ShowBattleWidget();
	RefreshUI();

	// 存档停在「选奖励」阶段 → 直接把奖励界面摆出来
	if (Session.HasPendingRewards())
	{
		ShowRewardScreen();
	}

	return true;
}

bool ATLWGameModeBase::StartNewGame()
{
	if (UTLWSaveLoadInGameSubsystem* Facade = GetSaveFacade())
	{
		Facade->DeleteSave();
	}

	const bool bStarted = StartNewRun(CurrentSeed);
	if (bStarted)
	{
		AutosaveNow();
	}
	return bStarted;
}

bool ATLWGameModeBase::CaptureSavePayload(FTLWSavePayload& OutPayload)
{
	TLW::FMatch* Match = Session.GetMatch();
	TLW::FRunState* RunState = Session.GetRunState();
	if (Match == nullptr || RunState == nullptr)
	{
		return false;
	}

	TLW::FRunSaveData Data = RunState->ToSaveData();
	Data.BattleSeed = Session.GetMatchSeed();
	Data.BattlePhase = Session.GetBattlePhase();
	if (const TLW::FOpponentProfile* Profile = Session.GetCurrentOpponent())
	{
		Data.OpponentId = Profile->Id;
	}

	OutPayload.ContentVersion = 1;
	OutPayload.bHasRun = FTLW_SLCodec::SerializeRun(Data, OutPayload.RunBytes);
	return OutPayload.bHasRun;
}

bool ATLWGameModeBase::ApplySavePayload(const FTLWSavePayload& InPayload)
{
	if (!InPayload.bHasRun)
	{
		return false;
	}

	TLW::FRunSaveData Data;
	if (!FTLW_SLCodec::DeserializeRun(InPayload.RunBytes, Data))
	{
		return false;
	}

	if (!EnsureLibraryLoaded())
	{
		return false;
	}

	if (!Session.RestoreFromSaveData(Library, Data, StatsFactory.Get()))
	{
		return false;
	}

	RefreshUI();
	return true;
}

bool ATLWGameModeBase::EnsureLibraryLoaded()
{
	UDataTable* Cards = LoadObject<UDataTable>(nullptr, CardsPath);
	UDataTable* Opponents = LoadObject<UDataTable>(nullptr, OpponentsPath);

	if (Cards == nullptr || Opponents == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("TLW：/Game/Data 的数据表缺失（DT_Cards / DT_Opponents）"));
		return false;
	}

	Library.Initialize(Cards, Opponents, TArray<FName>());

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
		PauseMenu->OnReloadRequested.AddDynamic(this, &ATLWGameModeBase::HandlePauseReloadClicked);
		PauseMenu->OnReturnToMainMenu.AddDynamic(this, &ATLWGameModeBase::HandlePauseMainMenuClicked);
	}

	BattleWidget->OnTurnSequenceFinished.AddDynamic(this, &ATLWGameModeBase::HandleTurnSequenceFinished);

	if (UTLWHandWidget* HandWidget = BattleWidget->GetHandWidget())
	{
		HandWidget->OnDragBegan.AddDynamic(this, &ATLWGameModeBase::HandleHandDragBegan);
		HandWidget->OnDragUpdated.AddDynamic(this, &ATLWGameModeBase::HandleHandDragUpdated);
		HandWidget->OnDragEnded.AddDynamic(this, &ATLWGameModeBase::HandleHandDragEnded);
	}

	for (int32 Index = 0; Index < 5; ++Index)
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

		// 换对手 → 战报清零，避免上一场的记录混进这一场
		if (Profile->Id != LastOpponentId)
		{
			LastOpponentId = Profile->Id;
			BattleWidget->ClearTurnLog();
		}
	}

	const TLW::FFactionState& Player = State.GetFaction(TLW::EFaction::Player);
	const TLW::FFactionState& Opponent = State.GetFaction(TLW::EFaction::Opponent);
	BattleWidget->SetResources(
		Opponent.Deck.NumDrawPile(),
		RunState->GetLampsRemaining(),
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
				// ● 的含义按视角分开：
				// - 玩家随从：本回合还能攻击几次（受召唤失调与已用次数影响）
				// - 对手随从：你结束回合后它会不会攻击（对手回合开始会重置已用次数，
				//   所以不能用 AttacksUsedThisTurn 判定，否则上个对手回合打过的牌会显示成 0）
				int32 RemainingAttacks = 0;
				if (Card->IsAlive())
				{
					if (Side == TLW::EFaction::Opponent)
					{
						// 判据：你结束回合后进入的敌方回合里，它会不会攻击。
						// 敌方回合开始时 BeginTurnFor 会清掉召唤失调并重置已用次数，
						// 所以只要它还活着，下一个敌方回合就能攻击（哪怕现在是刚召唤、带失调）。
						RemainingAttacks = FMath::Max(1, Card->AttacksPerTurn);
					}
					else
					{
						RemainingAttacks = Card->CanAttackNow()
							? FMath::Max(0, Card->AttacksPerTurn - Card->AttacksUsedThisTurn)
							: 0;
					}
				}
				BattleWidget->SetBoardCard(Side, Lane, false, Card->Definition.DisplayName, Card->Definition.Cost,
					Card->GetAttack(), Card->GetHealth(), Card->GetShield(), Card->Definition.RulesText,
					Card->Definition.Type == TLW::ECardType::Minion, RemainingAttacks, Card->AttacksPerTurn);
			}
			else
			{
				BattleWidget->SetBoardCard(Side, Lane, true, FText::GetEmpty(), 0, 0, 0, 0, FText::GetEmpty());
			}
		}
	}

	// 手牌
	const TArray<TLW::FCardInstance>& Hand = Player.Hand.GetCards();
	TArray<FTLWHandCardView> HandViews;
	HandViews.Reserve(Hand.Num());
	for (int32 Index = 0; Index < Hand.Num(); ++Index)
	{
		const TLW::FCardInstance& Card = Hand[Index];
		FTLWHandCardView View;
		View.HandIndex = Index;
		View.Name = Card.Definition.DisplayName;
		View.Cost = Card.Definition.Cost;
		View.bIsMinion = Card.Definition.Type == TLW::ECardType::Minion;
		View.Attack = Card.GetAttack();
		View.Health = Card.GetHealth();
		View.Shield = Card.GetShield();
		View.Description = Card.Definition.RulesText;
		View.bNeedsTarget = Card.Definition.Type == TLW::ECardType::Minion || Card.Definition.GetRequiredTargetKind() != TLW::ETargetKind::None;
		HandViews.Add(View);
	}

	if (UTLWHandWidget* HandWidget = BattleWidget->GetHandWidget())
	{
		HandWidget->SetHandCards(HandViews);
	}
	else
	{
		// 过渡：手牌控件还没放进 WBP 时，用旧的固定 5 格
		for (int32 Index = 0; Index < 5; ++Index)
		{
			if (HandViews.IsValidIndex(Index))
			{
				BattleWidget->SetHandCard(Index, true, HandViews[Index].Name, HandViews[Index].Cost, HandViews[Index].Attack,
					HandViews[Index].Health, HandViews[Index].Shield, HandViews[Index].Description, HandViews[Index].bIsMinion);
			}
			else
			{
				BattleWidget->SetHandCard(Index, false, FText::GetEmpty(), 0, 0, 0, 0, FText::GetEmpty());
			}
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
	// 演出还没播完就别受理新的结束回合
	if (BattleWidget != nullptr && BattleWidget->IsPlayingSequence())
	{
		return;
	}

	UE_LOG(LogTemp, Display, TEXT("TLW UI：结束回合"));
	PendingSequence = Session.EndPlayerTurn();

	if (UTLWActionButtonWidget* EndTurn = BattleWidget != nullptr ? BattleWidget->GetEndTurnButton() : nullptr)
	{
		EndTurn->SetInteractable(false);
	}

	if (BattleWidget != nullptr)
	{
		// 规则已经算完，界面按记录一步步播；播完再结算/存档/刷新
		BattleWidget->PlayTurnSequence(PendingSequence);
		return;
	}

	HandleTurnSequenceFinished();
}

void ATLWGameModeBase::HandleTurnSequenceFinished()
{
	// 演出播完：这时候状态与界面才对齐，结算与存档都放这里（Q5：演出播完再存档）
	if (Session.SettleMatchIfFinished())
	{
		// 自动存档先落到「刚打完」这个阶段
		AutosaveNow();

		if (Session.HasPendingRewards())
		{
			// 有奖励待领：先弹奖励界面，玩家点「继续」才进下一场
			ShowRewardScreen();
			return;
		}

		Session.StartCurrentMatch();
		AutosaveNow();
	}

	RefreshUI();

	if (UTLWActionButtonWidget* EndTurn = BattleWidget != nullptr ? BattleWidget->GetEndTurnButton() : nullptr)
	{
		EndTurn->SetInteractable(true);
	}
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
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr)
	{
		return;
	}

	TArray<FTLWPileCardView> Cards;
	CollectPileCards(PileKind, Cards);

	// 重复点按钮不该叠两层
	if (UTLWPileScreenWidget* Existing = Cast<UTLWPileScreenWidget>(Stack->GetTopWidget(ETLWUILayer::Popup)))
	{
		Stack->PopScreen(Existing);
	}

	TSubclassOf<UTLWUIScreen> ScreenClass = LoadScreenClass(TEXT("/Game/UI/WBP_PileScreen.WBP_PileScreen_C"));
	if (ScreenClass == nullptr)
	{
		return;
	}

	UTLWPileScreenWidget* Screen = Cast<UTLWPileScreenWidget>(Stack->PushScreen(ScreenClass, ETLWUILayer::Popup, TEXT("PileView")));
	if (Screen == nullptr)
	{
		return;
	}

	ActivePileScreen = Screen;
	Screen->OnClosed.RemoveDynamic(this, &ATLWGameModeBase::HandlePileScreenClosed);
	Screen->OnClosed.AddDynamic(this, &ATLWGameModeBase::HandlePileScreenClosed);

	// 只看牌堆：先退出选牌模式，避免「确定」键残留
	Screen->EndSelectMode();
	Screen->ShowPile(PileKind);
	Screen->ShowCards(Cards);

	UE_LOG(LogTemp, Display, TEXT("TLW UI：牌堆界面打开 kind=%d 张数=%d"), static_cast<int32>(PileKind), Cards.Num());
}

void ATLWGameModeBase::CollectPileCards(ETLWPileKind PileKind, TArray<FTLWPileCardView>& OutCards)
{
	OutCards.Reset();
	TLW::FMatch* Match = Session.GetMatch();
	if (Match == nullptr)
	{
		return;
	}

	const TLW::FCombatState& State = Match->GetState();
	const TLW::FFactionState& Player = State.GetFaction(TLW::EFaction::Player);

	auto AddDefinition = [&OutCards](const TLW::FCardDefinition& Definition)
	{
		FTLWPileCardView View;
		View.Name = Definition.DisplayName;
		View.Cost = Definition.Cost;
		View.bIsMinion = Definition.Type == TLW::ECardType::Minion;
		View.Attack = Definition.Attack;
		View.Health = Definition.Health;
		View.Shield = Definition.Shield;
		View.Description = Definition.RulesText;
		OutCards.Add(View);
	};

	auto AddInstance = [&OutCards](const TLW::FCardInstance& Card)
	{
		FTLWPileCardView View;
		View.Name = Card.Definition.DisplayName;
		View.Cost = Card.Definition.Cost;
		View.bIsMinion = Card.Definition.Type == TLW::ECardType::Minion;
		View.Attack = Card.GetAttack();
		View.Health = Card.GetHealth();
		View.Shield = Card.GetShield();
		View.Description = Card.Definition.RulesText;
		OutCards.Add(View);
	};

	switch (PileKind)
	{
	case ETLWPileKind::DrawPile:
		for (const TLW::FCardDefinition& Definition : Player.Deck.GetDrawPile())
		{
			AddDefinition(Definition);
		}
		break;

	case ETLWPileKind::DiscardPile:
		for (const TLW::FCardDefinition& Definition : Player.Deck.GetDiscardPile())
		{
			AddDefinition(Definition);
		}
		break;

	case ETLWPileKind::AllCards:
	default:
		for (const TLW::FCardInstance& Card : Player.Hand.GetCards())
		{
			AddInstance(Card);
		}
		for (int32 LaneIndex = 0; LaneIndex < TLW::Rules::LaneCount; ++LaneIndex)
		{
			if (const TLW::FCardInstance* Card = State.GetBoard().GetCard(TLW::EFaction::Player, static_cast<TLW::ELane>(LaneIndex)))
			{
				AddInstance(*Card);
			}
		}
		break;
	}
}

void ATLWGameModeBase::ShowPauseMenu()
{
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr || IsPauseMenuVisible())
	{
		return;
	}

	TSubclassOf<UTLWUIScreen> ScreenClass = LoadScreenClass(TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu_C"));
	if (ScreenClass == nullptr)
	{
		return;
	}

	UTLWPauseMenuWidget* Screen = Cast<UTLWPauseMenuWidget>(Stack->PushScreen(ScreenClass, ETLWUILayer::Modal, TEXT("Pause")));
	if (Screen == nullptr)
	{
		return;
	}

	Screen->OnResume.RemoveDynamic(this, &ATLWGameModeBase::HandlePauseResumeClicked);
	Screen->OnResume.AddDynamic(this, &ATLWGameModeBase::HandlePauseResumeClicked);
	Screen->OnReloadRequested.RemoveDynamic(this, &ATLWGameModeBase::HandlePauseReloadClicked);
	Screen->OnReloadRequested.AddDynamic(this, &ATLWGameModeBase::HandlePauseReloadClicked);
	Screen->OnReturnToMainMenu.RemoveDynamic(this, &ATLWGameModeBase::HandlePauseMainMenuClicked);
	Screen->OnReturnToMainMenu.AddDynamic(this, &ATLWGameModeBase::HandlePauseMainMenuClicked);
}

void ATLWGameModeBase::HidePauseMenu()
{
	if (UTLWUIStackSubsystem* Stack = GetUIStack())
	{
		if (UTLWPauseMenuWidget* Screen = Cast<UTLWPauseMenuWidget>(Stack->GetTopWidget(ETLWUILayer::Modal)))
		{
			Stack->PopScreen(Screen);
		}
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

void ATLWGameModeBase::HandlePauseReloadClicked()
{
	// 只有自动存档：这颗按钮的语义是「读回最近一次自动存档」
	HidePauseMenu();
	ContinueGame();
}

void ATLWGameModeBase::HandlePauseMainMenuClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("TLW UI：返回主菜单尚未接入"));
}

void ATLWGameModeBase::HandlePileScreenClosed()
{
	UTLWUIStackSubsystem* Stack = GetUIStack();
	if (Stack == nullptr)
	{
		return;
	}

	if (UTLWPileScreenWidget* Screen = Cast<UTLWPileScreenWidget>(Stack->GetTopWidget(ETLWUILayer::Modal)))
	{
		Stack->PopScreen(Screen);
	}
	else if (UTLWPileScreenWidget* PopupScreen = Cast<UTLWPileScreenWidget>(Stack->GetTopWidget(ETLWUILayer::Popup)))
	{
		Stack->PopScreen(PopupScreen);
	}

	ActivePileScreen = nullptr;
	RefreshRewardScreen();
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
	const bool bPlayed = PlayCard(Card->CardSlotIndex, LaneIndex, Rejection);
	UE_LOG(LogTemp, Display, TEXT("TLW UI：手牌点击 下标=%d 落点=%d 成功=%d 拒绝码=%d"),
		Card->CardSlotIndex, LaneIndex, bPlayed ? 1 : 0, Rejection);
	RefreshUI();
}

int32 ATLWGameModeBase::PreviewPlay(int32 HandIndex, int32 LaneIndex) const
{
	TLW::FMatch* Match = const_cast<TLW::FSession&>(Session).GetMatch();
	if (Match == nullptr || LaneIndex < 0 || LaneIndex >= TLW::Rules::LaneCount)
	{
		return static_cast<int32>(TLW::EPlayRejection::NoLegalTarget);
	}

	TLW::FPlayRequest Request;
	Request.HandIndex = HandIndex;
	Request.Lane = static_cast<TLW::ELane>(LaneIndex);
	return static_cast<int32>(TLW::FPlayValidator::Validate(Match->GetState(), TLW::EFaction::Player, Request));
}

void ATLWGameModeBase::HandleHandDragBegan(int32 HandIndex, FVector2D ScreenPosition)
{
	if (BattleWidget == nullptr)
	{
		return;
	}

	DraggingHandIndex = HandIndex;
	PendingLaneIndex = INDEX_NONE;
	bPendingValid = false;
	BattleWidget->BeginAim(ScreenPosition);
}

void ATLWGameModeBase::HandleHandDragUpdated(int32 HandIndex, FVector2D ScreenPosition)
{
	if (BattleWidget == nullptr)
	{
		return;
	}

	TLW::FMatch* Match = Session.GetMatch();
	if (Match == nullptr)
	{
		return;
	}

	TLW::FCombatState& State = Match->GetState();
	const TLW::FCardInstance* Instance = State.GetFaction(TLW::EFaction::Player).Hand.GetAt(HandIndex);
	if (Instance == nullptr)
	{
		return;
	}

	const bool bNeedsTarget = Instance->Definition.Type == TLW::ECardType::Minion
		|| Instance->Definition.GetRequiredTargetKind() != TLW::ETargetKind::None;

	// 该牌要求落在哪一侧：随从与「指向己方」都要己方卡位，「指向敌方」要敌方卡位
	TLW::EFaction RequiredSide = TLW::EFaction::Player;
	if (Instance->Definition.Type != TLW::ECardType::Minion
		&& Instance->Definition.GetRequiredTargetKind() == TLW::ETargetKind::EnemyMinion)
	{
		RequiredSide = TLW::EFaction::Opponent;
	}

	TLW::EFaction HitSide = TLW::EFaction::Player;
	TLW::ELane HitLane = TLW::ELane::Left;
	UTLWCardWidget* HitCard = BattleWidget->HitTestBoardCard(ScreenPosition, HitSide, HitLane);

	int32 LaneIndex = INDEX_NONE;
	bool bValid = false;

	if (bNeedsTarget)
	{
		// 命中卡位且「侧」正确，才继续问规则层
		if (HitCard != nullptr && HitSide == RequiredSide)
		{
			LaneIndex = static_cast<int32>(HitLane);
			bValid = PreviewPlay(HandIndex, LaneIndex) == static_cast<int32>(TLW::EPlayRejection::None);
		}
	}
	else
	{
		// 无目标卡：拖到棋盘区域松手即生效，落点由规则层的自动选路给
		const bool bOverBoard = BattleWidget->IsPointerOverBoard(ScreenPosition);
		LaneIndex = TLW::UI::PickLaneForCard(State, TLW::EFaction::Player, *Instance);
		bValid = bOverBoard && LaneIndex != INDEX_NONE
			&& PreviewPlay(HandIndex, LaneIndex) == static_cast<int32>(TLW::EPlayRejection::None);
	}

	PendingLaneIndex = bValid ? LaneIndex : INDEX_NONE;
	bPendingValid = bValid;

	BattleWidget->UpdateAim(ScreenPosition, bValid);

	// 命中哪一侧就高亮哪一侧：侧不对时该卡位变红，提示「放错了」
	if (HitCard != nullptr)
	{
		const bool bSideOk = !bNeedsTarget || HitSide == RequiredSide;
		BattleWidget->HighlightDropTarget(true, HitSide, HitLane, bSideOk && bValid);
	}
	else
	{
		BattleWidget->HighlightDropTarget(false, HitSide, HitLane, false);
		if (bNeedsTarget)
		{
			BattleWidget->LogBoardCardRects(ScreenPosition);
		}
	}

	// 诊断：把命中结果与指针打出来，定位「明明在卡位上却没命中」的问题
	if (!bValid)
	{
		const int32 ProbeLane = (HitCard != nullptr) ? static_cast<int32>(HitLane) : 0;
		UE_LOG(LogTemp, Display, TEXT("TLW UI：拖拽未通过 牌=%s 类型=%d 目标类型=%d 需侧=%d 命中=%s 侧=%d 路=%d 拒绝码=%d"),
			*Instance->Definition.DisplayName.ToString(),
			static_cast<int32>(Instance->Definition.Type),
			static_cast<int32>(Instance->Definition.GetRequiredTargetKind()),
			static_cast<int32>(RequiredSide),
			HitCard ? TEXT("是") : TEXT("否"),
			static_cast<int32>(HitSide), static_cast<int32>(HitLane),
			PreviewPlay(HandIndex, ProbeLane));
	}
}

void ATLWGameModeBase::HandleHandDragEnded(int32 HandIndex, FVector2D ScreenPosition, bool bCancelled)
{
	if (BattleWidget != nullptr)
	{
		BattleWidget->EndAim();
	}

	const bool bValid = bPendingValid && PendingLaneIndex != INDEX_NONE && !bCancelled;
	const int32 LaneIndex = PendingLaneIndex;

	DraggingHandIndex = INDEX_NONE;
	PendingLaneIndex = INDEX_NONE;
	bPendingValid = false;

	if (!bValid)
	{
		UE_LOG(LogTemp, Display, TEXT("TLW UI：拖拽取消 下标=%d 指针=(%.0f, %.0f)"), HandIndex, ScreenPosition.X, ScreenPosition.Y);
		return;
	}

	int32 Rejection = 0;
	const bool bPlayed = PlayCard(HandIndex, LaneIndex, Rejection);
	UE_LOG(LogTemp, Display, TEXT("TLW UI：拖拽出牌 下标=%d 落点=%d 成功=%d 拒绝码=%d"), HandIndex, LaneIndex, bPlayed ? 1 : 0, Rejection);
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
	if (bOk)
	{
		// 进入战斗时自动存档
		AutosaveNow();
	}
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

	// 出牌前先把这张牌的名字记下来（成功后才写进战报）
	FText PlayedName = FText::GetEmpty();
	if (TLW::FMatch* Match = Session.GetMatch())
	{
		if (const TLW::FCardInstance* Card = Match->GetState().GetFaction(TLW::EFaction::Player).Hand.GetAt(HandIndex))
		{
			PlayedName = Card->Definition.DisplayName;
		}
	}

	const TLW::EPlayRejection Rejection = Session.PlayCard(HandIndex, static_cast<TLW::ELane>(LaneIndex));
	OutRejection = static_cast<int32>(Rejection);

	if (Rejection == TLW::EPlayRejection::None && BattleWidget != nullptr && !PlayedName.IsEmpty())
	{
		const TCHAR* LaneName = (LaneIndex == 0) ? TEXT("左路") : ((LaneIndex == 1) ? TEXT("中路") : TEXT("右路"));
		BattleWidget->AddReportLine(FText::FromString(FString::Printf(TEXT("你打出 %s 到%s"), *PlayedName.ToString(), LaneName)), true);
	}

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