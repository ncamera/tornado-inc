using UnrealBuildTool;

public class TornadoIncEditorTarget : TargetRules
{
    public TornadoIncEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("TornadoInc");
    }
}
