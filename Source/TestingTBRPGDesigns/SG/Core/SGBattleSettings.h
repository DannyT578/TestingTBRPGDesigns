#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SGBattleSettings.generated.h"

class ASGEnemyUnit;
class UCameraModifier;
class USGBattleTransition;
class UWorld;

/**
 * Project-wide battle tuning, shown in Edit > Project Settings > Game > Shadowbound Gulf Battle
 * and saved to Config/DefaultGame.ini.
 *
 * Why Developer Settings: these values belong to no single asset or actor (the battle subsystem
 * is created automatically, so it has no Details panel). Developer Settings give them an editor
 * UI and a config file without any extra code.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shadowbound Gulf Battle"))
class TESTINGTBRPGDESIGNS_API USGBattleSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USGBattleSettings();

	// ---- Combat formula (USGDamageExecution / USGAttackAbility) ----

	// How much of the defender's Defense is subtracted from the attacker's Attack.
	UPROPERTY(Config, EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float DefenseWeight = 0.5f;

	// Every hit does at least this much.
	UPROPERTY(Config, EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float MinimumDamage = 1.0f;

	// Random spread: 0.1 = damage varies +/-10%.
	UPROPERTY(Config, EditAnywhere, Category = "Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float DamageVariance = 0.1f;

	// Crit chance per point of Luck (0.02 = Luck 5 gives 10%).
	UPROPERTY(Config, EditAnywhere, Category = "Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float CritChancePerLuck = 0.02f;

	UPROPERTY(Config, EditAnywhere, Category = "Combat", meta = (ClampMin = "1"))
	float CritMultiplier = 1.5f;

	// ---- Turn pacing ----

	// Pause before an enemy acts, so the player can read whose turn it is.
	UPROPERTY(Config, EditAnywhere, Category = "Turns", meta = (ClampMin = "0", Units = "s"))
	float EnemyThinkSeconds = 0.6f;

	// Pause after any action before the next turn starts.
	UPROPERTY(Config, EditAnywhere, Category = "Turns", meta = (ClampMin = "0", Units = "s"))
	float TurnGapSeconds = 0.4f;

	// How long "VICTORY" shows before the transition back to exploration.
	UPROPERTY(Config, EditAnywhere, Category = "Turns", meta = (ClampMin = "0", Units = "s"))
	float VictoryHoldSeconds = 1.5f;

	// Extra time on the victory screen when the hero levels up, so the new skills can be read (M6).
	UPROPERTY(Config, EditAnywhere, Category = "Turns", meta = (ClampMin = "0", Units = "s"))
	float LevelUpHoldSeconds = 2.5f;

	// Heal the hero to full after a win. There are no items yet (Item is stubbed), so without this
	// every fight would chip away at HP with no way back.
	UPROPERTY(Config, EditAnywhere, Category = "Turns")
	bool bRestoreHeroAfterVictory = true;

	// ---- Effects and gear (post-slice feedback) ----

	// A skill buff never lasts longer than this many of its owner's turns (whatever the skill asset says),
	// and its aura goes with it. Everything is cleared when the battle ends either way.
	UPROPERTY(Config, EditAnywhere, Category = "Effects", meta = (ClampMin = "1"))
	int32 MaxBuffTurns = 2;

	// One-shot battle VFX (skill impacts, boss phase, beast summon) are stopped after this long, even if
	// the Niagara system loops. Several pack systems are "Infinite" and would otherwise never end.
	UPROPERTY(Config, EditAnywhere, Category = "Effects", meta = (ClampMin = "0.2", Units = "s"))
	float MaxEffectSeconds = 2.5f;

	// Changing an accessory in battle (the Gear action) costs this many of the hero's turns, unless the
	// accessory sets its own. The beast's gear is quicker to swap than the hero's.
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = "1"))
	int32 HeroSwapTurns = 2;

	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = "1"))
	int32 BeastSwapTurns = 1;

	// ---- Debug ----

	// The hero attacks the first living enemy automatically on its turn. For automated testing
	// and balance runs (watch whole fights play out); leave off for normal play.
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bDebugAutoBattle = false;

	// Auto battle also plays the aim ring: it holds and releases at the aligned moment +/- a random
	// offset up to this, so a test run scores a mix of Perfect / Good / Miss with the real rules.
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (ClampMin = "0", Units = "s", EditCondition = "bDebugAutoBattle"))
	float DebugAutoAimJitterSeconds = 0.25f;

	// Auto battle also reacts to enemy reaction windows (parries): the chance it presses as each window
	// opens. 1 = always (every enemy attack is a Perfect Defense), 0 = never.
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bDebugAutoBattle"))
	float DebugAutoReactChance = 0.75f;

	// Shows a cue over the hero while a reaction window is open. A learning/tuning aid: the real game
	// reads the enemy's animation, so turn this off to judge the windows by eye.
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bShowReactionWindows = true;

	// Input replay for automated tests (my tools can't press keys in PIE). Comma list played through the
	// controller's real input handlers, one step every DebugInputStepSeconds:
	//   menu confirm back up down left right   - the keys
	//   waitturn                               - wait until the battle menu is waiting for a command
	//   hold:<seconds>                         - pause (e.g. for a screenshot)
	//   auto                                   - turn the player's Auto battle on for this session (not saved)
	// Empty = off. Keep empty for play.
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	FString DebugInputScript;

	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (ClampMin = "0.05", Units = "s"))
	float DebugInputStepSeconds = 0.6f;

	// Starts straight in exploration (no title screen). For automated tests; keep off for play.
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bSkipTitleScreen = false;

	// ---- UI ----

	// Battle HUD widget. Empty = the C++ greybox HUD (USGBattleHUD). A WBP_ subclass can restyle it.
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<class USGBattleHUD> BattleHUDClass;

	// ---- Stages (decision 0005) ----

	// Stage used when a formation doesn't name one.
	UPROPERTY(Config, EditAnywhere, Category = "Stages")
	TSoftObjectPtr<UWorld> DefaultStage;

	// Stage used for formations with a boss that don't name one.
	UPROPERTY(Config, EditAnywhere, Category = "Stages")
	TSoftObjectPtr<UWorld> DefaultBossStage;

	// Where stages are streamed in, far from any exploration level so the two never overlap or
	// see each other. Stages are small; one location is reused because only one battle runs at a time.
	UPROPERTY(Config, EditAnywhere, Category = "Stages")
	FVector StageLocation = FVector(0.0, 200000.0, 0.0);

	// ---- Transition ----

	// Look of the exploration <-> battle transition. Empty = plain camera fade (USGBattleTransition).
	UPROPERTY(Config, EditAnywhere, Category = "Transition")
	TSoftClassPtr<USGBattleTransition> TransitionClass;

	// Time to cover the screen before the world swaps.
	UPROPERTY(Config, EditAnywhere, Category = "Transition", meta = (ClampMin = "0.05", Units = "s"))
	float CoverSeconds = 0.7f;

	// Time to reveal the new world after the swap.
	UPROPERTY(Config, EditAnywhere, Category = "Transition", meta = (ClampMin = "0.05", Units = "s"))
	float RevealSeconds = 0.5f;

	// ---- Camera / units ----

	// Added to the player's camera during battle (the owner's sway by default). Empty = no modifier.
	UPROPERTY(Config, EditAnywhere, Category = "Camera")
	TSoftClassPtr<UCameraModifier> BattleCameraModifierClass;

	// What spawns for each formation slot. Lets a Blueprint subclass (e.g. with hit VFX) replace
	// the C++ class without code changes. Empty = ASGEnemyUnit.
	UPROPERTY(Config, EditAnywhere, Category = "Units")
	TSoftClassPtr<ASGEnemyUnit> EnemyUnitClass;
};
