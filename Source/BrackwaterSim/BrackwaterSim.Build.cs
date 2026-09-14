using UnrealBuildTool;
public class BrackwaterSim : ModuleRules
{
    public BrackwaterSim(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        PublicDependencyModuleNames.Add("Core");
    }
}
