using UnrealBuildTool;

public class GraphicsLabEditor : ModuleRules
{
    public GraphicsLabEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "UnrealGraphicsLab",
                "Slate",
                "SlateCore",
                "ToolMenus",
                "ContentBrowser",
                "UnrealEd",
                "AssetRegistry"
            }
        );
    }
}