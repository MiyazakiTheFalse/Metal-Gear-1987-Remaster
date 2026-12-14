using UnrealBuildTool;
public class MGRemasterEditorTarget : TargetRules
{
    public MGRemasterEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        // Pin each supported engine's defaults; do not opt into future changes silently.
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
