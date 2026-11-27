// Fill out your copyright notice in the Description page of Project Settings.


#include "SG/Battle/SGBattleCameraSwayModifier.h"

USGBattleCameraSwayModifier::USGBattleCameraSwayModifier()
{
	// Starting values for the slow "Breathing" drift.
	PitchSway.Amplitude = 0.35f;
	PitchSway.Frequency = 0.25f;
	PitchSway.Phase = 0.0f;
	YawSway.Amplitude = 0.50f;
	YawSway.Frequency = 0.15f;
	YawSway.Phase = 0.15f;
	RollSway.Amplitude = 0.15f;
	RollSway.Frequency = 0.15f;
	RollSway.Phase = 0.20f;
	RightSway.Amplitude = 0.30f;
	RightSway.Frequency = 0.10f;
	RightSway.Phase = 0.05f;
	UpSway.Amplitude = 0.20f;
	UpSway.Frequency = 0.30f;
	UpSway.Phase = 0.25f;


	// Fade in/out when the modifier is enabled or disabled (UCameraModifier members)
	AlphaInTime = 0.5f;
	AlphaOutTime = 0.5f;
}

void USGBattleCameraSwayModifier::SetSwayIntensity(float NewTargetIntensity, float BlendSeconds)

{
	TargetIntensity = FMath::Max(0.f, NewTargetIntensity);

	if (BlendSeconds <= SMALL_NUMBER)
	{
		CurrentIntensity = TargetIntensity;
		IntensityBlendTime = 0.f;
	}
	else
	{
		IntensityBlendTime = FMath::Abs(TargetIntensity - CurrentIntensity) / BlendSeconds;
	}
}
void USGBattleCameraSwayModifier::SetMotionScale(float NewMotionScale)
{
	MotionScale = FMath::Clamp(NewMotionScale, 0.f, 1.f);
}

void USGBattleCameraSwayModifier::AddImpactShake(float Amplitude, float Seconds)
{
	if (Amplitude <= 0.f || Seconds <= 0.f)
	{
		return;
	}
	// A new hit replaces a weaker shake still running, but never cuts a stronger one short.
	if (Amplitude >= ShakeAmplitude * (ShakeDuration > 0.f ? ShakeRemaining / ShakeDuration : 0.f))
	{
		ShakeAmplitude = Amplitude;
		ShakeDuration = Seconds;
		ShakeRemaining = Seconds;
	}
}

bool USGBattleCameraSwayModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	// The base class updates Alpha
	Super::ModifyCamera(DeltaTime, InOutPOV);

	// Time-based rather than frame-based, so the sway looks the same at 20fps and 144fps
	SwayTime += DeltaTime;

	if (IntensityBlendTime > 0.f)
	{
		CurrentIntensity = FMath::FInterpConstantTo(CurrentIntensity, TargetIntensity, DeltaTime, IntensityBlendTime);
	}

	// Impact shake first: it must still play when the sway itself is turned down to zero.
	if (ShakeRemaining > 0.f)
	{
		ShakeRemaining = FMath::Max(ShakeRemaining - DeltaTime, 0.f);
		// Squared falloff: a hard jolt that settles quickly. Different phases per axis so it isn't a
		// straight diagonal wobble.
		const float Falloff = FMath::Square(ShakeRemaining / ShakeDuration);
		const float W = 2.f * UE_PI * ImpactShakeFrequency * (ShakeDuration - ShakeRemaining);
		const float Amp = ShakeAmplitude * Falloff * MotionScale;
		InOutPOV.Rotation += FRotator(Amp * FMath::Sin(W), Amp * 0.7f * FMath::Sin(W * 1.31f + 1.1f), Amp * 0.4f * FMath::Sin(W * 0.83f + 2.3f));
	}

	const float Scale = Alpha * CurrentIntensity * MotionScale;
	if (Scale <= SMALL_NUMBER)
	{
		return false; // No sway to apply
	}

	const FRotator RotationOffset(
		PitchSway.Evaluate(SwayTime),
		YawSway.Evaluate(SwayTime),
		RollSway.Evaluate(SwayTime));

	InOutPOV.Rotation += RotationOffset * Scale;

	// Location offset in camera space:

	const FVector LocalOffset(0.f, RightSway.Evaluate(SwayTime), UpSway.Evaluate(SwayTime));
	InOutPOV.Location += InOutPOV.Rotation.RotateVector(LocalOffset * Scale);

	return false; // Allow other modifiers to run
}