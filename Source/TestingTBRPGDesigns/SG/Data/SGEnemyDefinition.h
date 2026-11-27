#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SG/Data/SGUnitStats.h"
#include "SGEnemyDefinition.generated.h"

class UAnimationAsset;
class UAnimInstance;
class USkeletalMesh;
class USkeletalMeshComponent;

/**
 * One enemy TYPE ("Siege Minion", "Super Minion"...), authored as a DA_Enemy_* asset.
 *
 * It describes what an enemy is, not where it stands or how strong this copy is: the same
 * definition is reused by free-roam encounters (its look) and by battle formations (with a
 * per-slot level). M1 holds only visuals; M2 adds base stats/abilities, M7 adds attack rhythms.
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGEnemyDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	// Stats at level 1. A formation slot's Level scales them with StatGrowthPerLevel.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FSGUnitStats BaseStats;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FSGUnitStats StatGrowthPerLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<USkeletalMesh> Mesh;

	// If set, drives the mesh with this Animation Blueprint (used once enemies get real ABPs).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	TSubclassOf<UAnimInstance> AnimClass;

	// Used when AnimClass is empty: loops a single clip. Paragon Minions ship without Animation
	// Blueprints, so an idle loop is all a free-roam enemy needs for now.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	// ---- Battle animations (single clips; Paragon minions have no Anim Blueprints) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UAnimationAsset> AttackAnimation;

	// When, after the attack animation starts, the hit lands (damage applied, target flinches).
	// M5 replaces this with AnimNotifyState reaction windows authored on the animation itself.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle", meta = (ClampMin = "0", Units = "s"))
	float AttackImpactSeconds = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UAnimationAsset> HitReactAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UAnimationAsset> DeathAnimation;

	// Offset from the owning actor's origin to the mesh: imported meshes rarely share UE's
	// "feet at origin, facing +X" convention (Paragon meshes face +Y).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FTransform MeshOffset;

	/** Puts this enemy's mesh and animation on a component. Safe in the editor (construction scripts). */
	void ApplyToMesh(USkeletalMeshComponent* MeshComponent) const;
};
