using UnrealBuildTool;

public class UnrealGraphicsLabTarget : TargetRules
{
	public UnrealGraphicsLabTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "UnrealGraphicsLab", "GraphicsLabShaders" });
	}
}