using UnrealBuildTool;

public class FactoryAnomalies : ModuleRules
{
    public FactoryAnomalies(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "FactoryParts" });
    }
}
