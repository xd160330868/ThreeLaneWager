#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	void FCombatState::InitializeMatch(
		int32 OpeningScale,
		const TArray<FCardDefinition>& PlayerDeck,
		int32 InPlayerMaxEnergy,
		const TArray<FCardDefinition>& OpponentDeck,
		int32 InOpponentMaxEnergy,
		int32 InSeed,
		IMatchValueFactory* StatsFactory)
	{
		Board.Reset();

		// 刻度秤：有工厂（GAS）就让它承载，否则用内存实现
		if (StatsFactory != nullptr)
		{
			if (TSharedPtr<IScaleState> GasScale = StatsFactory->CreateScaleState(OpeningScale))
			{
				Scale = FScale(GasScale);
			}
			else
			{
				Scale.SetValue(OpeningScale);
			}
		}
		else
		{
			Scale.SetValue(OpeningScale);
		}

		Factions[0].Initialize(EFaction::Player, InPlayerMaxEnergy, PlayerDeck, InSeed);

		// 对手用派生种子：两边牌组相同时不能洗出同一套顺序（否则手牌完全一样）
		const int32 OpponentSeed = static_cast<int32>((static_cast<uint32>(InSeed) * 2654435761u) ^ 0x5F3759DFu);
		Factions[1].Initialize(EFaction::Opponent, InOpponentMaxEnergy, OpponentDeck, OpponentSeed);

		Factions[0].Deck.StatsFactory = StatsFactory;
		Factions[1].Deck.StatsFactory = StatsFactory;

		// 能量：有工厂（GAS）就换成 AttributeSet 承载
		if (StatsFactory != nullptr)
		{
			if (TSharedPtr<IResourcePool> PlayerPool = StatsFactory->CreateResourcePool(EFaction::Player, InPlayerMaxEnergy, 0))
			{
				Factions[0].SetResourcePool(PlayerPool);
			}
			if (TSharedPtr<IResourcePool> OpponentPool = StatsFactory->CreateResourcePool(EFaction::Opponent, InOpponentMaxEnergy, 0))
			{
				Factions[1].SetResourcePool(OpponentPool);
			}
		}

		Phase = EMatchPhase::NotStarted;
		Result = EMatchResult::InProgress;
		SideToAct = EFaction::Player;
		TurnNumber = 0;
		OpponentTurnCount = 0;
		Seed = InSeed;
	}

	FBoard& FCombatState::GetBoard() { return Board; }
	const FBoard& FCombatState::GetBoard() const { return Board; }
	FScale& FCombatState::GetScale() { return Scale; }
	const FScale& FCombatState::GetScale() const { return Scale; }

	FFactionState& FCombatState::GetFaction(EFaction Side)
	{
		return Factions[Side == EFaction::Player ? 0 : 1];
	}

	const FFactionState& FCombatState::GetFaction(EFaction Side) const
	{
		return Factions[Side == EFaction::Player ? 0 : 1];
	}

	EFaction FCombatState::GetSideToAct() const { return SideToAct; }
	void FCombatState::SetSideToAct(EFaction InSide) { SideToAct = InSide; }
	EMatchPhase FCombatState::GetPhase() const { return Phase; }
	void FCombatState::SetPhase(EMatchPhase InPhase) { Phase = InPhase; }
	EMatchResult FCombatState::GetResult() const { return Result; }
	void FCombatState::SetResult(EMatchResult InResult) { Result = InResult; }
	int32 FCombatState::GetTurnNumber() const { return TurnNumber; }
	void FCombatState::IncrementTurnNumber() { ++TurnNumber; }
	int32 FCombatState::GetOpponentTurnCount() const { return OpponentTurnCount; }
	void FCombatState::IncrementOpponentTurnCount() { ++OpponentTurnCount; }
	EOpponentRule FCombatState::GetOpponentRule() const { return OpponentRule; }
	void FCombatState::SetOpponentRule(EOpponentRule InRule) { OpponentRule = InRule; }
	int32 FCombatState::GetSeed() const { return Seed; }

	FCombatState FCombatState::MakeSimulationCopy() const
	{
		FCombatState Copy = *this;

		for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
		{
			FFactionState& Faction = Copy.Factions[SideIndex];
			const FFactionState& Source = Factions[SideIndex];

			// 能量：换成当前值的内存池
			Faction.Pool = MakeShared<FPlainResourcePool>(Source.GetMaxEnergy(), Source.GetEnergy());

			// 手牌：数值快照
			for (int32 Index = 0; Index < Faction.Hand.GetCards().Num(); ++Index)
			{
				const_cast<FCardInstance&>(Faction.Hand.GetCards()[Index]).SnapshotStats();
			}
		}

		// 棋盘：数值快照（FBoard 内部存 TOptional<FCardInstance>，逐个替换）
		for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
		{
			const EFaction Side = (SideIndex == 0) ? EFaction::Player : EFaction::Opponent;
			for (int32 LaneIndex = 0; LaneIndex < Rules::LaneCount; ++LaneIndex)
			{
				const ELane Lane = static_cast<ELane>(LaneIndex);
				if (FCardInstance* Card = Copy.Board.GetCard(Side, Lane))
				{
					Card->SnapshotStats();
				}
			}
		}

		// 刻度秤：换成当前值的内存实现
		Copy.Scale = FScale(MakeShared<FPlainScaleState>(Scale.GetValue()));
		return Copy;
	}

	void FCombatState::Reset()
	{
		Board.Reset();
		Scale.SetValue(0);
		Factions[0].Reset();
		Factions[1].Reset();
		Phase = EMatchPhase::NotStarted;
		Result = EMatchResult::InProgress;
		SideToAct = EFaction::Player;
		TurnNumber = 0;
		OpponentTurnCount = 0;
		OpponentRule = EOpponentRule::None;
		Seed = 0;
	}
}
