using UnrealBuildTool;
public class BrackwaterTarget : TargetRules
{
    public BrackwaterTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.AddRange(new[] { "Brackwater", "BrackwaterSim" });
    }
}
