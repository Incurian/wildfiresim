using UnrealBuildTool;

public class WildfireUEClient : ModuleRules {
  public WildfireUEClient(ReadOnlyTargetRules Target) : base(Target) {
    PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

    PublicDependencyModuleNames.AddRange(new[] {
      "Core",
      "CoreUObject",
      "DeveloperSettings",
      "Engine",
      "Json",
      "JsonUtilities"
    });

    PrivateDependencyModuleNames.AddRange(new[] {
      "InputCore",
      "Networking",
      "Sockets"
    });
  }
}
