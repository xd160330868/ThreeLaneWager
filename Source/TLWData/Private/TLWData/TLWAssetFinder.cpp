#include "TLWData/TLWAssetFinder.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Modules/ModuleManager.h"

namespace TLW
{
	UObject* FindAssetByName(const FName AssetName)
	{
		if (AssetName.IsNone())
		{
			return nullptr;
		}

		const FString ShortName = AssetName.ToString();

		// 1) 常见目录直连（命中率最高，也最快）
		static const TCHAR* CommonDirs[] = {
			TEXT("/Game/Data/"),
			TEXT("/Game/Data/DataTable/"),
			TEXT("/Game/Data/DataAssets/"),
			TEXT("/Game/Data/Effects/"),
			TEXT("/Game/Data/Opponents/"),
			TEXT("/Game/UI/"),
			TEXT("/Game/Maps/"),
		};

		for (const TCHAR* Dir : CommonDirs)
		{
			const FString Path = FString::Printf(TEXT("%s%s.%s"), Dir, *ShortName, *ShortName);
			if (UObject* Found = LoadObject<UObject>(nullptr, *Path))
			{
				return Found;
			}
		}

		// 2) 资产注册表：遍历 /Game 下的资产按短名匹配（资产被挪到任何目录都能找到）
		FAssetRegistryModule& RegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

		FARFilter Filter;
		Filter.PackagePaths.Add(TEXT("/Game"));
		Filter.bRecursivePaths = true;

		TArray<FAssetData> Candidates;
		RegistryModule.Get().GetAssets(Filter, Candidates);

		for (const FAssetData& Candidate : Candidates)
		{
			if (Candidate.AssetName == AssetName)
			{
				UE_LOG(LogTemp, Display, TEXT("TLW 资产查找：%s 实际位于 %s"), *ShortName, *Candidate.PackageName.ToString());
				return Candidate.GetAsset();
			}
		}

		// 用 Warning 而不是 Error：调用方可能只是先探测再创建（种子脚本就是这样）
		UE_LOG(LogTemp, Warning, TEXT("TLW 资产查找：找不到名为 %s 的资产"), *ShortName);
		return nullptr;
	}
}
