// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWData : ModuleRules
{
	public TLWData(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "TLWCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry" });
	}
}
