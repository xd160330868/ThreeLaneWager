// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWCore : ModuleRules
{
	public TLWCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "GameplayTags" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
