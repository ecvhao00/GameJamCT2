using UnrealBuildTool;
public class SpringDrop : ModuleRules
{
    public SpringDrop(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine"});
    }
}
