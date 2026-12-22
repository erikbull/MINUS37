using UnrealBuildTool;
public class Minus37 : ModuleRules {
 public Minus37(ReadOnlyTargetRules Target):base(Target) {
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","UMG","Slate","SlateCore"});
 }
}
