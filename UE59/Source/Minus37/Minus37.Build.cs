using UnrealBuildTool;
public class Minus37 : ModuleRules {
 public Minus37(ReadOnlyTargetRules Target):base(Target) {
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PrivateDependencyModuleNames.Add("SlateCore");
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"});
 }
}
