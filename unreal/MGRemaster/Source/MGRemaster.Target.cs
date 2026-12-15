using UnrealBuildTool;
public class MGRemasterTarget : TargetRules
{
    public MGRemasterTarget(TargetInfo Target) : base(Target)
    {
        // Platform policy: desktop/console-class gameplay, no phone/tablet builds.
        if (Target.Platform == UnrealTargetPlatform.Android || Target.Platform == UnrealTargetPlatform.IOS)
        {
            throw new BuildException("MGRemaster does not support Android or iOS. See docs/PLATFORM_POLICY.md.");
        }
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("MGRemaster");
    }
}
