// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class UltimateSoulsAdvance : ModuleRules
{
	public UltimateSoulsAdvance(ReadOnlyTargetRules Target) : base(Target)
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
			"EngineCameras"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"UltimateSoulsAdvance",
			"UltimateSoulsAdvance/Variant_Horror",
			"UltimateSoulsAdvance/Variant_Horror/UI",
			"UltimateSoulsAdvance/Variant_Shooter",
			"UltimateSoulsAdvance/Variant_Shooter/AI",
			"UltimateSoulsAdvance/Variant_Shooter/Enemies",
			"UltimateSoulsAdvance/Variant_Shooter/Skills",
			"UltimateSoulsAdvance/Variant_Shooter/UI",
			"UltimateSoulsAdvance/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
