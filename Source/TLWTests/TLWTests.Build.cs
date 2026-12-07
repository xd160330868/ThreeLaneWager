// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWTests : ModuleRules
{
	public TLWTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "TLWCore", "TLWRules", "TLWContent" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
