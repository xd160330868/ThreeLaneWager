#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

#include "Editor.h"
#include "FileHelpers.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "TLWGame/TLWUiGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 空关卡：这游戏只靠 UI，关卡里不需要任何东西。
 * 关卡自带的 GameMode 指到 ATLWUiGameMode（无 Pawn、鼠标能点 UI）。
 * 幂等：已经存在就只检查，不重建。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSeedMainMapTest, "ThreeLaneWager.Editor.03_SeedMainMap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSeedMainMapTest::RunTest(const FString& Parameters)
{
	const FString MapPackageName = TEXT("/Game/Maps/L_Main");

	if (FPackageName::DoesPackageExist(MapPackageName))
	{
		AddInfo(TEXT("L_Main 已存在，跳过创建"));
		return true;
	}

	UWorld* World = UEditorLoadingAndSavingUtils::NewBlankMap(false);
	if (!TestNotNull(TEXT("新建空关卡成功"), World))
	{
		return false;
	}

	AWorldSettings* WorldSettings = World->GetWorldSettings();
	if (!TestNotNull(TEXT("关卡有 WorldSettings"), WorldSettings))
	{
		return false;
	}

	// 关卡自己的 GameMode：纯 UI 对局
	WorldSettings->DefaultGameMode = ATLWUiGameMode::StaticClass();

	const bool bSaved = UEditorLoadingAndSavingUtils::SaveMap(World, MapPackageName);
	TestTrue(TEXT("空关卡存盘成功"), bSaved);
	TestTrue(TEXT("关卡文件已生成"), FPackageName::DoesPackageExist(MapPackageName));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
