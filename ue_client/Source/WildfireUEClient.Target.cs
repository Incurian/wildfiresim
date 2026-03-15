using UnrealBuildTool;
using System.Collections.Generic;

public class WildfireUEClientTarget : TargetRules {
  public WildfireUEClientTarget(TargetInfo Target) : base(Target) {
    Type = TargetType.Game;
    DefaultBuildSettings = BuildSettingsVersion.V6;
    IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
    ExtraModuleNames.Add("WildfireUEClient");
  }
}

