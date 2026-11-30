#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SGUserSettings.generated.h"

/** The player's own choices (Tab menu > Settings). Saved to the "SGUserSettings" save slot. */
USTRUCT()
struct FSGUserSettingsData
{
	GENERATED_BODY()

	// ---- Gameplay ----
	UPROPERTY() int32 Difficulty = 1;       // 0 Story, 1 Normal, 2 Hard
	UPROPERTY() int32 BattleSpeed = 0;      // 0 Normal, 1 Fast, 2 Fastest (pauses between turns)
	UPROPERTY() bool bAutoBattle = false;   // the hero picks its own actions
	// ---- Assists ----
	UPROPERTY() int32 AimRingSpeed = 1;     // 0 Slow, 1 Normal
	UPROPERTY() bool bParryAssist = false;  // earlier orb windows, no lockout after a mistimed parry
	UPROPERTY() bool bShowParryCue = true;  // the "!" over the hero while a window is open
	// ---- Feel ----
	UPROPERTY() bool bScreenShake = true;
	UPROPERTY() bool bHitStop = true;
	// ---- Controls ----
	UPROPERTY() float MouseSensitivity = 1.0f;
	UPROPERTY() float StickSensitivity = 1.0f;
	UPROPERTY() bool bInvertY = false;
	// ---- Audio ----
	UPROPERTY() int32 MasterVolume = 100;   // percent
};

UCLASS()
class TESTINGTBRPGDESIGNS_API USGSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() FSGUserSettingsData Data;
};

/**
 * Player settings (post-slice): loaded when the game starts, saved whenever the Tab menu changes one.
 *
 * Gameplay code asks for the scaled value it needs (PaceScale, DamageToHeroScale...) instead of reading
 * the raw choice, so the meaning of "Hard" lives in one place. Display settings (quality, window mode,
 * VSync, frame limit) are NOT here: UGameUserSettings already stores and applies those.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGUserSettings : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The settings for WorldContext's game, or null (editor world, no game instance). */
	static USGUserSettings* Get(const UObject* WorldContext);
	/** Same, but defaults when there is no game instance: safe to call from anywhere. */
	static const FSGUserSettingsData& GetData(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	FSGUserSettingsData& Edit() { return Data; }
	const FSGUserSettingsData& View() const { return Data; }

	/** Writes the save slot and applies what needs pushing (volume). Call after any change. */
	void SaveAndApply();
	void ResetToDefaults();

	// ---- What the choices mean ----
	static float PaceScale(const UObject* WorldContext);          // x on the pauses between turns
	static float DamageToHeroScale(const UObject* WorldContext);
	static float DamageToEnemyScale(const UObject* WorldContext);
	static float AimSpeedScale(const UObject* WorldContext);      // x on the aim ring's clock
	static float ParryWindowScale(const UObject* WorldContext);   // x on orb windows

	static FText DifficultyLabel(int32 Value);
	static FText BattleSpeedLabel(int32 Value);

private:
	void Apply();

	FSGUserSettingsData Data;
};
