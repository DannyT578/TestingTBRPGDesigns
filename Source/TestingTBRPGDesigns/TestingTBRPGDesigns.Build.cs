// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class TestingTBRPGDesigns : ModuleRules
{
	public TestingTBRPGDesigns(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets code include project headers by their path from the module root, e.g.
		// #include "SG/Characters/SGHeroCharacter.h". UBT doesn't add the module root by default,
		// and full paths keep includes unambiguous as the SG/ folder tree grows.
		PublicIncludePaths.Add(ModuleDirectory);
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore",

			// Gameplay Ability System. Public because our public headers expose GAS types
			// (UAbilitySystemComponent, FGameplayTag, UGameplayAbility) to Blueprint subclasses.
			"GameplayAbilities", // ASC, AttributeSet, GameplayAbility, GameplayEffect
			"GameplayTags",      // FGameplayTag / FGameplayTagContainer (states, reaction types)
			"GameplayTasks",     // AbilityTasks (wait for montage, wait for gameplay event)

			"EnhancedInput",     // input actions + mapping contexts (keyboard/mouse and gamepad)
			"DeveloperSettings", // UDeveloperSettings base for Project Settings pages (USGBattleSettings)
			"Niagara",           // Niagara systems on the beast (eruption burst)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			// UMG widgets (turn queue, aim ring, spirit meter) are declared in C++ base classes;
			// Slate/SlateCore are required by UMG.
			"UMG", "Slate", "SlateCore",
		});

		// Editor-only tooling (SG/Editor: the combat content commandlet). Never linked into a packaged game.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"UnrealEd",                  // commandlet support, saving packages
				"AnimationBlueprintLibrary", // notify tracks / notify states on montages, pose sampling
				"AssetRegistry",
			});
		}
	}
}
