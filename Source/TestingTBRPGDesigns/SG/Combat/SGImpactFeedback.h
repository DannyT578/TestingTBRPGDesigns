#pragma once

#include "CoreMinimal.h"

class AActor;
struct FSGAimGradeTuning;

/**
 * "Game feel" at the moment a hit lands: hitstop and camera shake (M4).
 *
 * Hitstop freezes only the actors in the exchange (attacker, its beast, the victim) through
 * AActor::CustomTimeDilation, not the whole world: the HUD, timers and camera keep running, so the
 * freeze reads as weight on the blow instead of a frame drop.
 */
namespace SGImpactFeedback
{
	/** Plays Tuning's hitstop on Actors and its shake on the local player's battle camera. */
	void Play(const UObject* WorldContext, const TArray<AActor*>& Actors, const FSGAimGradeTuning& Tuning);

	/** Same, from raw values (parries and enemy hits have no aim grade). 0 = no hitstop / no shake. */
	void Play(const UObject* WorldContext, const TArray<AActor*>& Actors, float HitstopSeconds, float ShakeAmplitude, float ShakeSeconds);
}
