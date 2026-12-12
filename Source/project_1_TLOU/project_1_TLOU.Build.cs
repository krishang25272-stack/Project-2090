// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class project_1_TLOU : ModuleRules
{
	public project_1_TLOU(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "NavigationSystem", "PhysicsCore", "AnimationCore", "SlateCore" });
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AnimGraph", "MeshDescription", "StaticMeshDescription", "AudioEditor" });
		}

		PublicIncludePaths.AddRange(new string[] {
			"project_1_TLOU",
			"project_1_TLOU/Variant_Platforming",
			"project_1_TLOU/Variant_Platforming/Animation",
			"project_1_TLOU/Variant_Combat",
			"project_1_TLOU/Variant_Combat/AI",
			"project_1_TLOU/Variant_Combat/Animation",
			"project_1_TLOU/Variant_Combat/Gameplay",
			"project_1_TLOU/Variant_Combat/Interfaces",
			"project_1_TLOU/Variant_Combat/UI",
			"project_1_TLOU/Variant_SideScrolling",
			"project_1_TLOU/Variant_SideScrolling/AI",
			"project_1_TLOU/Variant_SideScrolling/Gameplay",
			"project_1_TLOU/Variant_SideScrolling/Interfaces",
			"project_1_TLOU/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
