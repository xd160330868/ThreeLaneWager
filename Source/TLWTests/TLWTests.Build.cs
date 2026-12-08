// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWTests : ModuleRules
{
	public TLWTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "GameplayAbilities", "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities" });
		PrivateDependencyModuleNames.AddRange(new string[] { "UMG", "Slate", "SlateCore", "InputCore", "TLWGame", "TLWSaveLoad", "TLWSaveLoadInGame" });
	}
}
