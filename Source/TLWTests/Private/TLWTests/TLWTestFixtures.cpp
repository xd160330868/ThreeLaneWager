#include "TLWTestFixtures.h"

#include "TLWCore/TLWCombatState.h"

namespace TLW
{
	namespace Test
	{
		FCardDefinition MakeCard(FName Id, int32 Cost, int32 Attack, int32 Health, bool bCharge, int32 Shield)
		{
			FCardDefinition Definition;
			Definition.Id = Id;
			Definition.DisplayName = FText::FromName(Id);
			Definition.Cost = Cost;
			Definition.Attack = Attack;
			Definition.Health = Health;
			Definition.Type = ECardType::Minion;
			if (bCharge)
	{
		FCardEffect Charge;
		Charge.Kind = EEffectKind::GrantCharge;
		Charge.TargetKind = ETargetKind::SelfLane;
		Charge.Trigger = ETriggerKind::None;
		Definition.Effects.Add(Charge);
	}
			Definition.Shield = Shield;
			return Definition;
		}

		void PlaceCard(FCombatState& State, EFaction Side, ELane Lane, const FCardDefinition& Definition, IMatchValueFactory* StatsFactory, bool bReadyToAttack)
		{
			// 测试局面的实例号与真实对局隔开，避免断言里出现"恰好对上"的巧合
			static int32 NextTestInstanceId = 1000;

			FCardInstance Card;
			Card.ResetForPlay(Definition, Side, NextTestInstanceId++, StatsFactory);
			Card.bSummoningSick = !bReadyToAttack;
			State.GetBoard().Place(Side, Lane, Card);
		}
	}
}
