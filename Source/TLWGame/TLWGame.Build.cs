// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWGame : ModuleRules
{
	public TLWGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG" });
		PrivateDependencyModuleNames.AddRange(new string[] { "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities", "TLWSaveLoad", "TLWSaveLoadInGame", "Slate", "SlateCore", "InputCore" });
	}
}
