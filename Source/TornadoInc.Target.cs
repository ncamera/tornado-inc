using UnrealBuildTool;

public class TornadoIncTarget : TargetRules
{
    public TornadoIncTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("TornadoInc");
    }
}
