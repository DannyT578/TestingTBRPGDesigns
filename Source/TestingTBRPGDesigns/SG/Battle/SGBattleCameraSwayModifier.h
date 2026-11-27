// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "SGBattleCameraSwayModifier.generated.h"


/**
  *One axis of sway: two layered sine waves at non-harmonic freq
*/
USTRUCT(BlueprintType)
struct FSGBattleSwayAxis
{
	GENERATED_BODY()
	// Peak offset. Degrees for rot, centimeters for transl.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sway", meta = (ClampMin = "0.0"))
	float Amplitude = 0.0f;

	// Base freq in Hz. keep each axis different
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sway", meta = (ClampMin = "0.0"))
	float Frequency = 0.25f;

	// Starting phase in radians so the axes don't all start at zero together
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sway")
	float Phase = 0.0f;

	float Evaluate(double Time) const
	{
		const double TwoPi = 2.0 * UE_DOUBLE_PI;
		const double GoldenRatio = 1.618;
		// The second wave sits at a golden ration so the pattern doesn't repeat
		const double WaveA = FMath::Sin(TwoPi * Frequency * Time + Phase);
		const double WaveB = FMath::Sin(TwoPi * Frequency * GoldenRatio * Time + Phase);

		return static_cast<float>(Amplitude * (0.7 * WaveA + 0.3 * WaveB)); // 70% of the first wave, 30% of the second wave
	}
};

/**
 *  Adds a slow, organic sway on top of whatever the view target ring arm + camera) produces.
 *  Intensity is driven from battle camer mode and accessibility settings. (never decides on its own (haven't implemented that yet but it's set up)
 */
UCLASS(Blueprintable, BlueprintType)
class TESTINGTBRPGDESIGNS_API USGBattleCameraSwayModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	USGBattleCameraSwayModifier();

	// Blend the sway toward a target intensity. 
	UFUNCTION(BlueprintCallable, Category = "Battle Camera")
	void SetSwayIntensity(float NewTargetIntensity, float BlendSeconds = 0.35f);

	// Accessibility multiplier (Reduces sway for players who prefer less motion)
	UFUNCTION(BlueprintCallable, Category = "Battle Camera")
	void SetMotionScale(float NewMotionScale);

	UFUNCTION(BlueprintPure, Category = "Battle Camera")
	float GetCurrentSwayIntensity() const { return CurrentIntensity; }

	// A short, fast, decaying shake on top of the sway (attack impacts, M4). Amplitude in degrees.
	// Lives here rather than in a UCameraShakeBase asset: the engine's shake patterns are in the
	// EngineCameras plugin, and one tiny decaying wobble doesn't justify another plugin dependency.
	UFUNCTION(BlueprintCallable, Category = "Battle Camera")
	void AddImpactShake(float Amplitude, float Seconds);
	

	// UCameraModifier interface
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	// End UCameraModifier interface

protected:
	// Rotation sway
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway|Rotation")
	FSGBattleSwayAxis PitchSway;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway|Rotation")
	FSGBattleSwayAxis YawSway;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway|Rotation")
	FSGBattleSwayAxis RollSway;

	//Location sway (centimeters, in camera space).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway|Location")
	FSGBattleSwayAxis RightSway;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway|Location")
	FSGBattleSwayAxis UpSway;

	// Impact shake frequency in Hz (fast compared with the sway, so it reads as a jolt).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Shake", meta = (ClampMin = "1.0"))
	float ImpactShakeFrequency = 22.0f;

private:
	// plain members: runtime state only, doesn't need to be exposed to blueprints

	double SwayTime = 0.0; // Time accumulator for sway evaluation
	float CurrentIntensity = 1.0f; // Current sway intensity (0.0 to 1.0)
	float TargetIntensity = 1.0f; // Target sway intensity (0.0 to 1.0)
	float IntensityBlendTime = 0.0f; // Time remaining to blend to target intensity
	float MotionScale = 1.0f; // Accessibility multiplier for motion (0.0 to 1.0)

	float ShakeAmplitude = 0.0f;  // peak of the current impact shake (degrees)
	float ShakeDuration = 0.0f;
	float ShakeRemaining = 0.0f;


};
