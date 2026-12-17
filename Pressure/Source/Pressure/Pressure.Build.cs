// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Pressure : ModuleRules
{
	public Pressure(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"RenderCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "EngineSettings" });

		PublicIncludePaths.AddRange(new string[] {
			"Pressure",
			"Pressure/Weapons",
			"Pressure/Variant_Horror",
			"Pressure/Variant_Horror/UI",
			"Pressure/Variant_Shooter",
			"Pressure/Variant_Shooter/AI",
			"Pressure/Variant_Shooter/UI",
			"Pressure/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
