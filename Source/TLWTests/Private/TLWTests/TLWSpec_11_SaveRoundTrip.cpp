#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWRulesConstants.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 验收标准 11：存档写入后重新读取，状态与写入前一致（第 8 节末、第 11 节第 11 条）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_11_SaveRoundTrip, "ThreeLaneWager.Day4.11_SaveRoundTrip", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_11_SaveRoundTrip::RunTest(const FString& Parameters)
{
	using namespace TLW;

	TArray<FName> Starter;
	for (int32 Index = 0; Index < Rules::StarterDeckSize; ++Index)
	{
		Starter.Add(FName(*FString::Printf(TEXT("Save%d"), Index)));
	}

	FRunState Run;
	Run.StartNewRun(4242, Starter);
	Run.AddTurns(17);
	Run.AddElapsedSeconds(123.5);
	Run.RegisterMatchWin();
	Run.RegisterMatchLoss();
	Run.AddRewardCard(TEXT("Sword"));

	FRunSaveData Saved = Run.ToSaveData();
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes, true);
	TestTrue(TEXT("写档成功"), Saved.Serialize(Writer));
	TestTrue(TEXT("确实写出了字节"), Bytes.Num() > 0);

	FRunSaveData Loaded;
	FMemoryReader Reader(Bytes, true);
	TestTrue(TEXT("读档成功"), Loaded.Serialize(Reader));

	TestEqual(TEXT("版本一致"), Loaded.SaveVersion, FRunSaveData::CurrentVersion);
	TestEqual(TEXT("种子一致"), Loaded.Seed, Saved.Seed);
	TestEqual(TEXT("场次一致"), Loaded.MatchIndex, Saved.MatchIndex);
	TestEqual(TEXT("灯数一致"), Loaded.LampsRemaining, Saved.LampsRemaining);
	TestEqual(TEXT("总回合数一致"), Loaded.TotalTurns, Saved.TotalTurns);
	TestEqual(TEXT("用时一致"), Loaded.ElapsedSeconds, Saved.ElapsedSeconds);
	TestTrue(TEXT("通关标记一致"), Loaded.bCleared == Saved.bCleared);
	TestEqual(TEXT("牌组张数一致"), Loaded.PlayerDeck.Num(), Saved.PlayerDeck.Num());
	TestTrue(TEXT("奖励记录一致"), Loaded.TakenRewards == Saved.TakenRewards);

	bool bDeckSame = Loaded.PlayerDeck.Num() == Saved.PlayerDeck.Num();
	for (int32 Index = 0; Index < Loaded.PlayerDeck.Num() && Index < Saved.PlayerDeck.Num(); ++Index)
	{
		if (Loaded.PlayerDeck[Index] != Saved.PlayerDeck[Index])
		{
			bDeckSame = false;
		}
	}
	TestTrue(TEXT("牌组逐张一致"), bDeckSame);

	FRunState Restored;
	TestTrue(TEXT("恢复进 FRunState 成功"), Restored.RestoreFromSaveData(Loaded));
	TestEqual(TEXT("恢复后场次一致"), Restored.GetMatchIndex(), Run.GetMatchIndex());
	TestEqual(TEXT("恢复后灯数一致"), Restored.GetLampsRemaining(), Run.GetLampsRemaining());
	TestEqual(TEXT("恢复后总回合数一致"), Restored.GetTotalTurns(), Run.GetTotalTurns());
	TestEqual(TEXT("恢复后牌组张数一致"), Restored.GetPlayerDeck().Num(), Run.GetPlayerDeck().Num());

	FRunSaveData WrongVersion;
	WrongVersion.SaveVersion = FRunSaveData::CurrentVersion + 1;
	TestFalse(TEXT("版本不兼容被拒"), Run.RestoreFromSaveData(WrongVersion));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
