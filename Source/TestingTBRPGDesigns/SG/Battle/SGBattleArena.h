#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SGBattleArena.generated.h"

class UArrowComponent;
class UCameraComponent;

/**
 * The STAGE of a battle: where the hero stands, where each formation slot stands, and where the
 * battle camera looks from. Placed by a designer in each room that hosts battles.
 *
 * It holds no rules (USGBattleSubsystem owns those - decision 0004). Positions are components,
 * so they show as arrows in the editor and can be dragged into place per room. All positions sit
 * on the FLOOR; the subsystem lifts each unit by its own capsule half-height.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGBattleArena : public AActor
{
	GENERATED_BODY()

public:
	ASGBattleArena();

	FTransform GetHeroSpot() const;

	/** World transform of a formation slot. Returns false if the slot index has no position. */
	bool GetEnemySpot(int32 ArenaSlot, FTransform& OutSpot) const;

	FTransform GetBossSpot() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UArrowComponent> HeroSpot;

	// One per regular formation slot (index = FSGFormationSlot::ArenaSlot).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TArray<TObjectPtr<UArrowComponent>> EnemySpots;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UArrowComponent> BossSpot;

	// The battle view. The subsystem makes this arena the player's view target, and UE uses the
	// first active camera component of a view-target actor.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UCameraComponent> BattleCamera;
};
