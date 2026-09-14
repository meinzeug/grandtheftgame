using UnrealBuildTool;
public class BrackwaterEditorTarget : TargetRules
{
    public BrackwaterEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.AddRange(new[] { "Brackwater", "BrackwaterSim" });
    }
}
