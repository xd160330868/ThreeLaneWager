// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWGame : ModuleRules
{
	public TLWGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "TLWSaveLoad", "TLWSaveLoadInGame" });
		PrivateDependencyModuleNames.AddRange(new string[] { "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities", "Slate", "SlateCore", "InputCore" });
	}
}