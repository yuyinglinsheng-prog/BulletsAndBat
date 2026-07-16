// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BulletsAndBats : ModuleRules
{
	public BulletsAndBats(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate",
			"MassEntity",
			"MassCommon",
			"MassSimulation",
			"MassMovement",
			"MassNavigation",
			"MassSpawner",
			"MassSignals",
			"MassRepresentation",
			"MassLOD",
			"MassActors",
			"CommonInput",
			"CommonUI",
            "DeveloperSettings"
        });

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"BulletsAndBats",
			"BulletsAndBats/Public/Survivor",
			"BulletsAndBats/Public/BNB_Mass",
			"BulletsAndBats/Public/BNB_Mass/EntityRegistry",
			"BulletsAndBats/Public/BNB_Mass/Representation",
			"BulletsAndBats/Public/BNB_Mass/Movement",
			"BulletsAndBats/Public/BNB_Mass/Buff",
			"BulletsAndBats/Public/BNB_Mass/Death",
			"BulletsAndBats/Public/BNB_Mass/Projectile",
			"BulletsAndBats/Public/BNB_Mass/Skill",
			"BulletsAndBats/Public/BNB_Mass/EntityBuilders",
			"BulletsAndBats/Public/BNB_Mass/EntityBuilders/Traits",
			"BulletsAndBats/Public/BNB_Mass/Spawner",
			"BulletsAndBats/Public/SkillSystem",
			"BulletsAndBats/Public/SkillSystem/Nodes",
			"BulletsAndBats/Variant_Strategy",
			"BulletsAndBats/Variant_Strategy/UI",
			"BulletsAndBats/Variant_TwinStick",
			"BulletsAndBats/Variant_TwinStick/AI",
			"BulletsAndBats/Variant_TwinStick/Gameplay",
			"BulletsAndBats/Variant_TwinStick/UI",
			"BulletsAndBats/Public/BNB_UI",
			"BulletsAndBats/Public/BNB_UI/Foundation",
			"BulletsAndBats/Public/BNB_UI/AsyncActions",
			"BulletsAndBats/Public/BNB_UI/DataModels",
			"BulletsAndBats/Public/BNB_UI/Widgets",
			"BulletsAndBats/Public/BNB_Mass/GameData"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
