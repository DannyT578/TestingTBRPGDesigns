#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "SG/Combat/SGReactionHandler.h"
#include "SGProjectileNotify.generated.h"

class ASGProjectile;

/**
 * Fires a projectile from an attack montage (M5). Placed at the frame the shot leaves the weapon.
 *
 * Unlike a reaction-window notify, this one does NOT time the parry: the projectile does (its window
 * opens WindowSeconds before it reaches the target). So the parry cue for a ranged attack is the orb
 * you see coming, and a farther target simply means a later window.
 *
 * Like the window notify it only sends a GameplayEvent (Event.Attack.FireProjectile, OptionalObject = this)
 * to the mesh owner's ASC; the attack ability spawns the shot, because only it knows the target.
 */
UCLASS(meta = (DisplayName = "SG Fire Projectile"))
class TESTINGTBRPGDESIGNS_API USGProjectileNotify : public UAnimNotify
{
	GENERATED_BODY()

public:
	USGProjectileNotify();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<ASGProjectile> ProjectileClass;

	// Bone or socket the shot starts from. If the mesh has none by that name, MuzzleOffset from the actor is used.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	FName MuzzleSocket;

	// Fallback start point, relative to the attacker (X forward, Z up).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	FVector MuzzleOffset = FVector(60.0, 0.0, 40.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "50", Units = "cm/s"))
	float Speed = 1100.0f;

	// The parry window: opens this long before the shot arrives, closes on arrival (= the hit).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0", Units = "s"))
	float WindowSeconds = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (Categories = "Reaction"))
	FGameplayTag ReactionType;

	// Unique within the montage, shared numbering with the window notifies.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "1"))
	int32 HitId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0"))
	float DamageScale = 1.0f;

	FSGHitSpec MakeHitSpec() const { return { ReactionType, HitId, DamageScale }; }

	/** World-space start point for a shot from MeshComp's owner. */
	FTransform GetMuzzleTransform(const USkeletalMeshComponent* MeshComp) const;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;
};
