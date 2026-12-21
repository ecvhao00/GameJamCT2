using UnrealBuildTool;
public class CoilCourier : ModuleRules
{
    public CoilCourier(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine","PhysicsCore","InputCore","EnhancedInput","Slate","SlateCore"});
    }
}
