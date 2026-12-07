// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWContent : ModuleRules
{
	public TLWContent(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "TLWCore", "TLWRules" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
