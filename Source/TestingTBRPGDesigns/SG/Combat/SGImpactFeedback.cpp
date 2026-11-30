#include "SG/Combat/SGImpactFeedback.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "SG/Battle/SGBattleCameraSwayModifier.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGUserSettings.h"

namespace
{
	// Near zero rather than zero: animation and movement stay "alive" (no divide-by-zero surprises in
	// code that divides by delta time) but nothing visibly moves.
	constexpr float HitstopDilation = 0.02f;
}

void SGImpactFeedback::Play(const UObject* WorldContext, const TArray<AActor*>& Actors, const FSGAimGradeTuning& Tuning)
{
	Play(WorldContext, Actors, Tuning.HitstopSeconds, Tuning.ShakeAmplitude, Tuning.ShakeSeconds);
}

void SGImpactFeedback::Play(const UObject* WorldContext, const TArray<AActor*>& Actors, float HitstopSeconds, float ShakeAmplitude, float ShakeSeconds)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	// Player settings can turn either off (motion comfort).
	const FSGUserSettingsData& User = USGUserSettings::GetData(World);
	HitstopSeconds = User.bHitStop ? HitstopSeconds : 0.0f;
	ShakeAmplitude = User.bScreenShake ? ShakeAmplitude : 0.0f;

	if (HitstopSeconds > 0.0f)
	{
		TArray<TWeakObjectPtr<AActor>> Frozen;
		for (AActor* Actor : Actors)
		{
			if (Actor)
			{
				Actor->CustomTimeDilation = HitstopDilation;
				Frozen.Add(Actor);
			}
		}
		// The world timer isn't affected by the actors' CustomTimeDilation, so this fires on real time.
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Frozen]()
		{
			for (const TWeakObjectPtr<AActor>& Actor : Frozen)
			{
				if (Actor.IsValid())
				{
					Actor->CustomTimeDilation = 1.0f;
				}
			}
		}), HitstopSeconds, false);
	}

	if (ShakeAmplitude > 0.0f)
	{
		const APlayerController* Player = World->GetFirstPlayerController();
		if (Player && Player->PlayerCameraManager)
		{
			// FindCameraModifierByClass matches the exact class, so ask for the one the battle added
			// (Project Settings may name a Blueprint subclass of the sway modifier).
			UClass* ModifierClass = GetDefault<USGBattleSettings>()->BattleCameraModifierClass.Get();
			if (USGBattleCameraSwayModifier* Camera = Cast<USGBattleCameraSwayModifier>(
				Player->PlayerCameraManager->FindCameraModifierByClass(ModifierClass ? ModifierClass : USGBattleCameraSwayModifier::StaticClass())))
			{
				Camera->AddImpactShake(ShakeAmplitude, ShakeSeconds);
			}
		}
	}
}
