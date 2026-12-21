using UnrealBuildTool;
public class Minus37Target : TargetRules {
 public Minus37Target(TargetInfo Target):base(Target) {
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
 ExtraModuleNames.Add("Minus37");
 }
}
