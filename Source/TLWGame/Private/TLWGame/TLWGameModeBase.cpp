#include "TLWGame/TLWGameModeBase.h"

#include "Engine/DataTable.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWContent/TLWRunState.h"
#include "TLWRules/TLWMatch.h"

namespace
{
	const TCHAR* CardsPath = TEXT("/Game/Data/DT_Cards.DT_Cards");
	const TCHAR* OpponentsPath = TEXT("/Game/Data/DT_Opponents.DT_Opponents");
	const TCHAR* RewardsPath = TEXT("/Game/Data/DT_Rewards.DT_Rewards");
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

bool ATLWGameModeBase::StartNewRun(int32 Seed)
{
	CurrentSeed = Seed;
	if (!EnsureLibraryLoaded())
	{
		return false;
	}
	return Session.StartNewRun(Library, Seed, StatsFactory.Get());
}

bool ATLWGameModeBase::RestartCurrentMatch()
{
	return Session.StartCurrentMatch();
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
	Session.EndPlayerTurn();
}

bool ATLWGameModeBase::AdvanceAfterMatch()
{
	if (!Session.SettleMatchIfFinished())
	{
		return false;
	}
	return Session.StartCurrentMatch();
}

int32 ATLWGameModeBase::GetScaleValue() const
{
	const TLW::FMatch* Match = const_cast<TLW::FSession&>(Session).GetMatch();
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

bool ATLWGameModeBase::IsMatchActive() const
{
	return Session.IsMatchActive();
}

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
