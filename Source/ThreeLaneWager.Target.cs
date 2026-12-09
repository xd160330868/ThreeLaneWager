// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class ThreeLaneWagerTarget : TargetRules
{
	public ThreeLaneWagerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		// 自动化测试只在编辑器里跑，不进游戏包
		ExtraModuleNames.AddRange(new string[] { "TLWGame", "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities" });
	}
}
