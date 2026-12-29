using UnrealBuildTool;
public class DeepDesertTarget : TargetRules {
 public DeepDesertTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
  ExtraModuleNames.Add("DeepDesert");
 }
}
