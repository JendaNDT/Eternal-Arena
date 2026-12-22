using UnrealBuildTool;

public class EternalArena : ModuleRules
{
    public EternalArena(ReadOnlyTargetRules Target) : base(Target)
    {
        // Keep Windows input macros local to their translation unit (notably RGB).
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "Json", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "Slate", "Sockets", "RenderCore", "RHI" });
        RuntimeDependencies.Add("$(ProjectDir)/Design/Priliv.json", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Design/Classic.json", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Design/Priliv.returns.json", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Design/Priliv.nav.json", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Design/Bots.json", StagedFileType.UFS);
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.Add("xinput9_1_0.lib");
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry" });
    }
}
