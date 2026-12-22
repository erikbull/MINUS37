using UnrealBuildTool;
public class Minus37 : ModuleRules {
 public Minus37(ReadOnlyTargetRules Target):base(Target) {
 PrivateIncludePaths.Add(ModuleDirectory);
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PrivateDependencyModuleNames.Add("Landscape");
 if(Target.bBuildEditor)PrivateDependencyModuleNames.Add("UnrealEd");
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","UMG","Slate","SlateCore"});
 }
}
