#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Engine/DataTable.h"
#include "UObject/SavePackage.h"

#include "TLWData/TLWAssetFinder.h"
#include "TLWData/TLWOpponentTableRow.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 把「战后奖励组成」写进 DT_Opponents 的 RewardKinds 列（幂等：已有值的行不动）。
 * 默认：第 1 场给一张卡；第 2、3 场给一张卡 + 一次删牌。之后可在编辑器里随意改。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSeedOpponentRewards, "ThreeLaneWager.Editor.06_SeedOpponentRewards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSeedOpponentRewards::RunTest(const FString& Parameters)
{
	const TCHAR* PackageName = TEXT("/Game/Data/DataTable/DT_Opponents");
	UDataTable* Table = TLW::FindAssetByNameAs<UDataTable>(TEXT("DT_Opponents"));
	if (!TestNotNull(TEXT("DT_Opponents 存在"), Table))
	{
		return false;
	}

	static const FString Context(TEXT("FTLWSeedOpponentRewards"));
	bool bChanged = false;

	// 第 1、2 场统一给「两张卡 + 一次删牌」；第 3 场保持表里已有配置。
	// 这里按值覆盖（不是"有值就跳过"），否则改了种子也不会生效。
	for (const FName& RowName : Table->GetRowNames())
	{
		FTLWOpponentTableRow* Row = Table->FindRow<FTLWOpponentTableRow>(RowName, Context, false);
		if (Row == nullptr || Row->MatchOrder > 2)
		{
			continue;
		}

		TArray<FName> Wanted;
		Wanted.Add(TEXT("AddCard"));
		Wanted.Add(TEXT("AddCard"));
		Wanted.Add(TEXT("RemoveCard"));

		if (Row->RewardKinds == Wanted)
		{
			continue;
		}

		Row->RewardKinds = Wanted;
		bChanged = true;
		AddInfo(FString::Printf(TEXT("%s 的 RewardKinds 改写为 %d 条"), *RowName.ToString(), Row->RewardKinds.Num()));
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
	UDataTable* Reloaded = TLW::FindAssetByNameAs<UDataTable>(TEXT("DT_Opponents"));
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