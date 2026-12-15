using UnrealBuildTool;
public class MGRemasterTarget : TargetRules
{
    public MGRemasterTarget(TargetInfo Target) : base(Target)
    {
        if (Target.Platform == UnrealTargetPlatform.Android || Target.Platform == UnrealTargetPlatform.IOS)
        {
            throw new BuildException("MGRemaster does not support Android or iOS. See docs/PLATFORM_POLICY.md.");
        }
        Type = TargetType.Game;
        // Match the editor's pinned defaults, without changing gameplay or save data.
#if UE_5_9_OR_LATER
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
#elif UE_5_8_OR_LATER
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
#elif UE_5_7_OR_LATER
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
#else
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
#endif
        ExtraModuleNames.Add("MGRemaster");
    }
}
