using UnrealBuildTool;

public class EternalArena : ModuleRules
{
    public EternalArena(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "Json", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.Add("Slate");
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry" });
    }
}
