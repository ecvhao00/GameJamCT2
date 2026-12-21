using UnrealBuildTool;
public class SpringDropEditorTarget : TargetRules
{
    public SpringDropEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("SpringDrop");
    }
}
