// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ThreeLaneWager : ModuleRules
{
	public ThreeLaneWager(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 规则层为纯 C++：只依赖 Core，不引入 UMG / Slate / 蓝图。
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// 模块根目录加入 include 路径，规则层按 "Rules/..." 相对包含。
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
