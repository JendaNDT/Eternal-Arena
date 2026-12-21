using UnrealBuildTool;

public class EternalArena : ModuleRules
{
    public EternalArena(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "Json", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "Sockets" });
        RuntimeDependencies.Add("$(ProjectDir)/Design/Classic.json", StagedFileType.UFS);
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.Add("xinput9_1_0.lib");
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry" });
    }
}
