using UnrealBuildTool;
public class DeepDesert : ModuleRules {
 public DeepDesert(ReadOnlyTargetRules Target) : base(Target) {
  // Loaded at runtime by FFileHelper, these are not referenced by a map.
  foreach (string data in new[] {"Window33.bin","Shelf34.bin","Spall35.bin","Light37.bin"})
   RuntimeDependencies.Add("$(ProjectDir)/Content/" + data, StagedFileType.UFS);
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","AudioMixer","ImageCore"});
 }
}
