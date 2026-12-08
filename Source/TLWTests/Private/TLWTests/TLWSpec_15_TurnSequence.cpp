#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWRules/TLWMatch.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 结束回合要留下「可演出」的记录：谁打了谁、打了多少、推了几格秤、对手出了什么牌。
 * 界面按这份记录逐步播放，所以字段缺失就会表现为「演出看不懂」。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_15_TurnSequence, "ThreeLaneWager.Day4.15_TurnSequence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_15_TurnSequence::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FInMemoryCardLibrary Library;
	const FName MinionId(TEXT("SeqMinion"));
	Library.Cards.Add(MinionId, Test::MakeCard(MinionId, 1, 3, 5));
	Library.StarterDeck.Add(MinionId);
	const FName ProfileId(TEXT("SeqOpponent"));
	FOpponentProfile Profile;
	Profile.Id = ProfileId;
	Profile.DisplayName = FText::FromString(TEXT("序列测试对手"));
	Profile.EnergyPerTurn = 3;
	Library.OpponentProfiles.Add(ProfileId, Profile);
	Library.OpponentOrder.Add(ProfileId);

	FSession Session;
	if (!TestTrue(TEXT("开局成功"), Session.StartNewRun(Library, 777)))
	{
		return false;
	}

	FCombatState& State = Session.GetMatch()->GetState();
	// 摆一张「已就绪」的己方随从在左路，确保攻击阶段一定有一步
	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("ReadyMinion"), 1, 3, 5));
	State.SetPhase(EMatchPhase::MainPhase);
	State.SetSideToAct(EFaction::Player);

	const FTLWTurnSequence Sequence = Session.EndPlayerTurn();

	TestEqual(TEXT("玩家攻击阶段有一步"), Sequence.PlayerAttack.Steps.Num(), 1);
	if (Sequence.PlayerAttack.Steps.Num() > 0)
	{
		const FAttackStep& Step = Sequence.PlayerAttack.Steps[0];
		TestEqual(TEXT("攻方在左路"), static_cast<int32>(Step.Lane), static_cast<int32>(ELane::Left));
		TestTrue(TEXT("攻方阵营是玩家"), Step.AttackerSide == EFaction::Player);
		TestTrue(TEXT("攻方卡 Id 有值"), !Step.AttackerCardId.IsNone());
		TestEqual(TEXT("打出的伤害 = 攻击力 3"), Step.Damage, 3);
		TestTrue(TEXT("空路推秤 ≥ 0"), Step.ScalePush >= 0);
	}

	// —— 受击方「打完这一击之后」的状态：界面必须能立刻更新，不能等整轮结算 ——
	TestEqual(TEXT("新回合能量已重置"), Sequence.PlayerEnergyAfter, Rules::PlayerMaxEnergy);
	TestTrue(TEXT("回合数已 +1"), Sequence.PlayerTurnNumberAfter >= 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS