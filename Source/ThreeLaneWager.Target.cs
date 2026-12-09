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

		// 正式版不带日志与控制台：即使有人传 -log，Shipping 也不会开控制台窗口
		if (Configuration == UnrealTargetConfiguration.Shipping)
		{
			bUseLoggingInShipping = false;
			bUseChecksInShipping = false;
		}
		// 自动化测试只在编辑器里跑，不进游戏包
		ExtraModuleNames.AddRange(new string[] { "TLWGame", "TLWCore", "TLWRules", "TLWContent", "TLWData", "TLWAbilities" });
	}
}
