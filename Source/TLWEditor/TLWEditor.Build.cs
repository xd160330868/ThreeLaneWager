// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TLWEditor : ModuleRules
{
	public TLWEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		// UE 5.8 的 ModuleType 只有 CPlusPlus / External；编辑器归属由 .uproject 的 "Type": "Editor" 决定
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "GameplayAbilities", "UnrealEd", "TLWCore", "TLWData", "TLWAbilities", "TLWGame" });
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
