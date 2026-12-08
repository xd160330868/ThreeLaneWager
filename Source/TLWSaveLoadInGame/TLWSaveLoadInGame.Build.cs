using UnrealBuildTool;

public class TLWSaveLoadInGame : ModuleRules
{
	public TLWSaveLoadInGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "TLWSaveLoad", "TLWCore", "TLWContent" });
	}
}
