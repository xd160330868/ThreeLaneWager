// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWRules : ModuleRules
{
	public TLWRules(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "TLWCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
