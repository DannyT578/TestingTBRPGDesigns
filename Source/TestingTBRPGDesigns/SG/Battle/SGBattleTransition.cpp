#include "SG/Battle/SGBattleTransition.h"

#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

UWorld* USGBattleTransition::GetWorld() const
{
	// Outer is the battle subsystem, which lives in the game world. The CDO (no world) returns null,
	// which is what lets the Blueprint editor treat this as a world-context object only on instances.
	const UObject* Outer = GetOuter();
	return (Outer && !HasAnyFlags(RF_ClassDefaultObject)) ? Outer->GetWorld() : nullptr;
}

void USGBattleTransition::Cover_Implementation(APlayerController* Player, float Seconds)
{
	if (Player && Player->PlayerCameraManager)
	{
		// bHoldWhenFinished = true: stay covered until Reveal, however long the stage takes to stream.
		Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, Seconds, FadeColor, /*bFadeAudio*/ false, /*bHoldWhenFinished*/ true);
	}
}

void USGBattleTransition::Reveal_Implementation(APlayerController* Player, float Seconds)
{
	if (Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, Seconds, FadeColor, /*bFadeAudio*/ false, /*bHoldWhenFinished*/ false);
	}
}
