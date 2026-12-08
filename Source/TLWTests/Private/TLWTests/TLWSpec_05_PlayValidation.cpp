#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWPlayValidator.h"
#include "TLWRules/TLWTurnEngine.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 5：能量不足、路已被占用、手牌已满时非法出牌被拒绝（第 11 节第 5 条）。
 * 注意「手牌已满」按可执行语义只约束加牌/抽牌，出牌会让手牌变少，因此不拒绝——见 docs/01 假设 6。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_05_PlayValidation, "ThreeLaneWager.Day1.05_PlayValidation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_05_PlayValidation::RunTest(const FString& Parameters)
{
	using namespace TLW;

	FCombatState State;
	State.InitializeMatch(0, TArray<FCardDefinition>(), Rules::PlayerMaxEnergy, TArray<FCardDefinition>(), 3, 5);
	FTurnEngine Engine(State, nullptr);
	Engine.StartMatch();

	FFactionState& Player = State.GetFaction(EFaction::Player);

	FCardInstance Card;
	Card.ResetForPlay(Test::MakeCard(TEXT("Grunt"), 2, 2, 2), EFaction::Player, 601);
	Player.Hand.AddCard(Card);

	TestTrue(TEXT("合法出牌通过校验"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::None);
	TestTrue(TEXT("不存在的出手下标被拒"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(9, ELane::Left)) == EPlayRejection::CardNotInHand);

	State.SetSideToAct(EFaction::Opponent);
	TestTrue(TEXT("不是自己的回合被拒"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::NotThatFactionTurn);
	State.SetSideToAct(EFaction::Player);

	State.SetPhase(EMatchPhase::AttackPhase);
	TestTrue(TEXT("非出牌阶段被拒"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::NotMainPhase);
	State.SetPhase(EMatchPhase::MainPhase);

	Player.SetEnergy(1);
	TestTrue(TEXT("能量不足被拒"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::NotEnoughEnergy);
	Player.SetEnergy(Rules::PlayerMaxEnergy);

	Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("Occupied"), 1, 1, 1));
	TestTrue(TEXT("路已被占用被拒"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Left)) == EPlayRejection::LaneOccupied);
	TestTrue(TEXT("同卡换一路可以出"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Right)) == EPlayRejection::None);

	// 塞到满（上限由 Rules::HandLimit 决定，别写死张数）
	int32 FillerIndex = 0;
	while (!Player.Hand.IsFull() && FillerIndex < Rules::HandLimit * 2)
	{
		FCardInstance Filler;
		Filler.ResetForPlay(Test::MakeCard(FName(*FString::Printf(TEXT("Filler%d"), FillerIndex)), 1, 1, 1), EFaction::Player, 610 + FillerIndex);
		Player.Hand.AddCard(Filler);
		++FillerIndex;
	}
	TestTrue(TEXT("手牌已塞满到上限"), Player.Hand.IsFull());
	TestTrue(TEXT("手牌满不阻碍出牌（出牌让手牌变少）"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Right)) == EPlayRejection::None);

	State.SetResult(EMatchResult::PlayerWon);
	State.SetPhase(EMatchPhase::Finished);
	TestTrue(TEXT("本场已结束时拒绝一切出牌"), FPlayValidator::Validate(State, EFaction::Player, FPlayRequest(0, ELane::Right)) == EPlayRejection::MatchFinished);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
