using UnrealBuildTool;
public class Minus37EditorTarget : TargetRules {
 public Minus37EditorTarget(TargetInfo Target):base(Target) {
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
 ExtraModuleNames.Add("Minus37");
 }
}
