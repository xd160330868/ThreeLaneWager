// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class ThreeLaneWagerEditorTarget : TargetRules
{
	public ThreeLaneWagerEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new string[] { "TLWGame", "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities", "TLWTests", "TLWEditor" });
	}
}
