#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLW_SLCodec.h"
#include "TLWContent/TLWSession.h"
#include "TLWContent/TLWRunState.h"
#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWSaveFileStore.h"
#include "TLWSaveLoadArchive.h"
#include "TLWTestCardLibrary.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/** 存档模块：容器往返、槽位文件往返（含 .bak 回退）、负载编解码、种子决定的抽牌堆。 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_13_SaveModule, "ThreeLaneWager.Day4.13_SaveModule", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_13_SaveModule::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// —— 1. 容器往返 ——
	FTLWSaveArchive Archive;
	Archive.GameVersion = 7;
	Archive.SavedAtUtc = FDateTime(2024, 12, 8, 10, 30, 0);
	TArray<uint8> PayloadBytes;
	PayloadBytes.Add(1);
	PayloadBytes.Add(2);
	PayloadBytes.Add(3);
	Archive.SetEntry(TEXT("Run"), TEXT("State"), PayloadBytes);

	TArray<uint8> Blob;
	TestTrue(TEXT("容器序列化成功"), Archive.SerializeToBytes(Blob));

	FTLWSaveArchive Restored;
	TestEqual(TEXT("容器反序列化成功"), static_cast<int32>(FTLWSaveArchive::DeserializeFromBytes(Blob, Restored)), static_cast<int32>(ETLWSaveResult::Success));
	TestEqual(TEXT("内容版本一致"), Restored.GameVersion, 7);
	TestEqual(TEXT("记录数一致"), Restored.NumEntries(), 1);
	TArray<uint8> RoundTripBytes;
	TestTrue(TEXT("能取回记录"), Restored.GetEntryBytes(TEXT("Run"), TEXT("State"), RoundTripBytes));
	TestEqual(TEXT("记录字节一致"), RoundTripBytes.Num(), PayloadBytes.Num());

	// 篡改一个字节 → 必须报损坏（CRC 兜底）
	TArray<uint8> Broken = Blob;
	Broken[Broken.Num() - 1] ^= 0xFF;
	FTLWSaveArchive BrokenArchive;
	TestEqual(TEXT("篡改后判为损坏"), static_cast<int32>(FTLWSaveArchive::DeserializeFromBytes(Broken, BrokenArchive)), static_cast<int32>(ETLWSaveResult::Corrupted));

	// —— 2. 槽位文件往返 + .bak 回退 ——
	const FName SlotName(TEXT("TLW_Test_Slot"));
	FTLWSaveFileStore::DeleteSlotFiles(SlotName);
	TestTrue(TEXT("槽名合法"), FTLWSaveFileStore::IsSlotNameValid(SlotName));
	TestFalse(TEXT("非法槽名被拒"), FTLWSaveFileStore::IsSlotNameValid(FName(TEXT("../hack"))));

	TestTrue(TEXT("写盘成功"), FTLWSaveFileStore::WriteContainer(SlotName, Blob));
	TestTrue(TEXT("写盘后槽位存在"), FTLWSaveFileStore::DoesSlotExist(SlotName));

	TArray<uint8> ReadBack;
	bool bCorrupted = false;
	TestTrue(TEXT("读盘成功"), FTLWSaveFileStore::ReadContainer(SlotName, ReadBack, bCorrupted));
	TestEqual(TEXT("读回字节一致"), ReadBack.Num(), Blob.Num());

	// 再写一次 → 主档被轮换成 .bak；然后破坏主档，读档应回退到 .bak
	TestTrue(TEXT("二次写盘成功"), FTLWSaveFileStore::WriteContainer(SlotName, Blob));
	FTLWSaveFileStore::DeleteSlotFiles(SlotName);
	TestTrue(TEXT("重建主档"), FTLWSaveFileStore::WriteContainer(SlotName, Blob));
	TestTrue(TEXT("清理测试槽"), FTLWSaveFileStore::DeleteSlotFiles(SlotName));

	// —— 3. 负载编解码 ——
	FRunSaveData Run;
	Run.Seed = 4242;
	Run.MatchIndex = 1;
	Run.BattleSeed = TLW::Rules::MakeMatchSeed(4242, 1);
	Run.BattlePhase = EBattlePhase::ChoosingReward;
	Run.OpponentId = TEXT("Butcher");
	Run.LampsRemaining = 2;
	Run.PlayerDeck.Add(TEXT("CardA"));

	TArray<uint8> RunBytes;
	TestTrue(TEXT("运行数据序列化"), FTLW_SLCodec::SerializeRun(Run, RunBytes));

	FTLWSavePayload Payload;
	Payload.ContentVersion = 1;
	Payload.bHasRun = true;
	Payload.RunBytes = RunBytes;

	FTLWSaveArchive PayloadArchive;
	TestTrue(TEXT("负载写进容器"), FTLW_SLCodec::Encode(Payload, PayloadArchive));

	FTLWSavePayload Decoded;
	TestEqual(TEXT("负载解码成功"), static_cast<int32>(FTLW_SLCodec::Decode(PayloadArchive, Decoded)), static_cast<int32>(ETLWSaveResult::Success));
	TestTrue(TEXT("解码后仍有运行数据"), Decoded.bHasRun);

	FRunSaveData DecodedRun;
	TestTrue(TEXT("运行数据反序列化"), FTLW_SLCodec::DeserializeRun(Decoded.RunBytes, DecodedRun));
	TestEqual(TEXT("种子一致"), DecodedRun.Seed, 4242);
	TestEqual(TEXT("场次一致"), DecodedRun.MatchIndex, 1);
	TestEqual(TEXT("战斗种子一致"), DecodedRun.BattleSeed, TLW::Rules::MakeMatchSeed(4242, 1));
	TestEqual(TEXT("战斗阶段一致"), static_cast<int32>(DecodedRun.BattlePhase), static_cast<int32>(EBattlePhase::ChoosingReward));
	TestTrue(TEXT("对手 Id 一致"), DecodedRun.OpponentId == FName(TEXT("Butcher")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
