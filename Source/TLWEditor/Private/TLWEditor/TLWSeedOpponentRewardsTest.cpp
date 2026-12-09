#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Engine/DataTable.h"
#include "UObject/SavePackage.h"

#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 把「战后奖励组成」写进 DT_Opponents 的 RewardKinds 列（幂等：已有值的行不动）。
 * 默认：第 1 场给一张卡；第 2、3 场给一张卡 + 一次删牌。之后可在编辑器里随意改。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSeedOpponentRewards, "ThreeLaneWager.Editor.06_SeedOpponentRewards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSeedOpponentRewards::RunTest(const FString& Parameters)
{
	const TCHAR* PackageName = TEXT("/Game/Data/DT_Opponents");
	UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Opponents.DT_Opponents"));
	if (!TestNotNull(TEXT("DT_Opponents 存在"), Table))
	{
		return false;
	}

	static const FString Context(TEXT("FTLWSeedOpponentRewards"));
	bool bChanged = false;

	for (const FName& RowName : Table->GetRowNames())
	{
		FTLWOpponentTableRow* Row = Table->FindRow<FTLWOpponentTableRow>(RowName, Context, false);
		if (Row == nullptr || Row->RewardKinds.Num() > 0)
		{
			continue;
		}

		Row->RewardKinds.Add(TEXT("AddCard"));
		if (Row->MatchOrder >= 2)
		{
			Row->RewardKinds.Add(TEXT("RemoveCard"));
		}

		bChanged = true;
		AddInfo(FString::Printf(TEXT("%s 的 RewardKinds 已写入: %d 条"), *RowName.ToString(), Row->RewardKinds.Num()));
	}

	if (!bChanged)
	{
		AddInfo(TEXT("所有对手都已配置奖励，跳过"));
		return true;
	}

	UPackage* Package = Table->GetOutermost();
	Package->MarkPackageDirty();

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_NoError;
	const FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	if (!TestTrue(TEXT("人格表存盘成功"), UPackage::SavePackage(Package, Table, *FileName, SaveArgs)))
	{
		return false;
	}

	// 存盘后重新加载，确认真的写进去了
	UDataTable* Reloaded = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Opponents.DT_Opponents"));
	if (TestNotNull(TEXT("重新加载成功"), Reloaded))
	{
		for (const FName& RowName : Reloaded->GetRowNames())
		{
			const FTLWOpponentTableRow* Row = Reloaded->FindRow<FTLWOpponentTableRow>(RowName, Context, false);
			if (Row != nullptr)
			{
				TestTrue(FString::Printf(TEXT("%s 的奖励已写入表"), *RowName.ToString()), Row->RewardKinds.Num() > 0);
			}
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
