#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SG/Data/SGUnitStats.h"
#include "SGEnemyDefinition.generated.h"

class UAnimationAsset;
class UAnimInstance;
class UAnimMontage;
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

	// XP the hero earns for defeating one of these, per enemy level (M6).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	int32 XPRewardPerLevel = 10;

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
	// Only used without an AttackMontage.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle", meta = (ClampMin = "0", Units = "s"))
	float AttackImpactSeconds = 0.4f;

	// The attack as a montage (M5): one or more hits, each marked by a USGReactionWindowNotifyState.
	// A hit lands when its window CLOSES; the hero can parry while it is open. Drag/resize the windows
	// in the montage editor to change the rhythm. When set, it replaces AttackAnimation/AttackImpactSeconds.
	// Must use the "DefaultSlot" slot (USGClipAnimInstance::MontageSlotName).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UAnimMontage> AttackMontage;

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
