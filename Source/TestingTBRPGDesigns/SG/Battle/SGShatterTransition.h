#pragma once

#include "CoreMinimal.h"
#include "SG/Battle/SGBattleTransition.h"
#include "SGShatterTransition.generated.h"

class APostProcessVolume;
class UMaterialInstanceDynamic;
class UMaterialInterface;

/**
 * E33-style transition: the screen cracks into glass shards that fall away to black; the reveal
 * runs the same effect backwards, so the battle stage reassembles from the shards.
 *
 * How: a post-process material (M_SG_TransitionShatter, one HLSL Custom node) whose "Progress"
 * scalar goes 0 -> 1 (cover) or 1 -> 0 (reveal). This class spawns an UNBOUND post-process volume
 * carrying that material and animates Progress with a timer. The volume lives in the persistent
 * level, so it stays on screen while the stage streams in underneath.
 *
 * Material and shard count are set in the Blueprint subclass BP_SGTransition_Shatter.
 */
UCLASS(Blueprintable)
class TESTINGTBRPGDESIGNS_API USGShatterTransition : public USGBattleTransition
{
	GENERATED_BODY()

public:
	virtual void Cover_Implementation(APlayerController* Player, float Seconds) override;
	virtual void Reveal_Implementation(APlayerController* Player, float Seconds) override;

protected:
	// Post-process material with a scalar "Progress" (0 = clear, 1 = black) and "ShardCount".
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shatter")
	TSoftObjectPtr<UMaterialInterface> ShatterMaterial;

	// Shard rows on screen (columns follow the 16:9 aspect). More = smaller glass pieces.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shatter", meta = (ClampMin = "1"))
	float ShardCount = 7.0f;

	// Draw on top of every other post-process volume in the level.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shatter")
	float VolumePriority = 1000.0f;

private:
	bool EnsureVolume();
	void Animate(float From, float To, float Seconds, bool bRemoveWhenDone);
	void StepAnimation();

	UPROPERTY()
	TObjectPtr<APostProcessVolume> Volume;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float AnimFrom = 0.0f;
	float AnimTo = 0.0f;
	float AnimSeconds = 1.0f;
	double AnimStartTime = 0.0;
	bool bRemoveWhenDone = false;
	FTimerHandle AnimTimer;
};
