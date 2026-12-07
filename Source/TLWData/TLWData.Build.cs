// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWData : ModuleRules
{
	public TLWData(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "TLWCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
