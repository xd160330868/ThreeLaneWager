// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWAbilities : ModuleRules
{
	public TLWAbilities(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayAbilities", "GameplayTags", "GameplayTasks", "TLWCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
