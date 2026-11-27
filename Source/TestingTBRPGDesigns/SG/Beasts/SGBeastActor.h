#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SGBeastActor.generated.h"

class ASGHeroCharacter;
class UAnimationAsset;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class USGClipAnimInstance;
class USkeletalMeshComponent;

/** What the beast is doing, as seen by the battle flow. */
UENUM(BlueprintType)
enum class ESGBeastState : uint8
{
	Hidden,      // exploring, or between battles: nothing visible
	Summoning,   // rising out of the hero's shadow
	Present,     // on the stage, tethered, idling or acting
	Dismissing,  // sinking back into the shadow
};

/**
 * The hero's spirit beast (the Rougarou; Paragon Rampage is the placeholder model).
 *
 * The Bible's core rule: hero and beast are ONE combat unit. So this is a plain AActor, not a combat
 * unit: no AbilitySystemComponent, no stats, no turn. The hero owns it and forwards the moments the
 * beast should react to (attack, hit, down). Everything here is presentation.
 *
 * The look, all built from engine features so no marketplace asset is modified:
 *  - Rising out of the shadow: the mesh starts SinkDepth below the floor (the stage floor hides it)
 *    and eases up. The floor alone would give a hard cut, so...
 *  - Shadow blend: an OVERLAY material (drawn over the mesh's own materials) darkens everything
 *    below a world-space height, ShadowLineZ. While summoning, the line starts above the beast's head
 *    (pure shadow silhouette) and slides down to the feet; dismissing reverses it.
 *  - Shadow pools: two dark decals on the floor, one under the beast and one under the hero.
 *  - Shadow link: a third, stretched decal on the floor from the hero's pool to the beast's, so the
 *    hero's shadow visibly reaches out to the beast. It follows (and stretches with) the beast's leap.
 *    Replaced an in-air spline tether (owner feedback 2026-11-27: read as a cord, not a shadow).
 *
 * Subclass in Blueprint (BP_SGBeast_Rougarou) to pick the mesh, animations, materials and tuning.
 */
UCLASS(Abstract, Blueprintable)
class TESTINGTBRPGDESIGNS_API ASGBeastActor : public AActor
{
	GENERATED_BODY()

public:
	ASGBeastActor();

	virtual void Tick(float DeltaSeconds) override;

	/** The hero this beast belongs to. Called once by the hero when it spawns its beast. */
	void BindToHero(ASGHeroCharacter* InHero);

	/** Places the beast at its home spot next to the hero (call before Summon, once the hero stands on its battle spot). */
	void AnchorToHero();

	/** Starts rising out of the hero's shadow. Returns how long until the beast is Present. */
	float Summon();

	/** Starts sinking back into the shadow. Returns how long until it is Hidden. */
	float Dismiss();

	/** Gone at once, no animation (the screen is covered, or the battle was aborted). */
	void HideImmediately();

	/**
	 * Leap at Target, strike, leap back. The beast's timing becomes the attack's timing, so the hit
	 * registers when the claws land. Outputs seconds from now to impact and to the end of the action.
	 */
	void JoinAttack(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds);

	/** A support/defend skill: the beast plays Animation in place (a roar). Returns its length (0 = none). */
	float PlaySupportAnimation(UAnimationAsset* Animation);

	USkeletalMeshComponent* GetMesh() const { return Mesh; }

	/** The hero (= the unit) was hit: the beast flinches. */
	void PlayHitReaction();

	/**
	 * The hero parried (M5): the beast steps between the hero and Attacker and plays its block. Called
	 * once per parried hit; the first call steps in, later ones replay the block from where it stands.
	 */
	void CoverBlock(AActor* Attacker);

	/** The incoming attack is over: walk back to the home spot. */
	void EndCover();

	UFUNCTION(BlueprintPure, Category = "Beast")
	ESGBeastState GetBeastState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Beast")
	bool IsPresent() const { return State == ESGBeastState::Present; }

	UFUNCTION(BlueprintPure, Category = "Beast")
	FText GetBeastName() const { return BeastName; }

protected:
	virtual void BeginPlay() override;

	// ---- Components ----

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	// Dark pool on the floor under the beast.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDecalComponent> BeastShadowPool;

	// Dark pool under the hero: the "hero's shadow" the beast comes out of and stays linked to.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDecalComponent> HeroShadowPool;

	// Long shadow on the floor joining the hero's pool to the beast's: the hero's shadow reaching out
	// to the beast. Stretched and turned every frame, so it follows the beast's leap.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDecalComponent> ShadowLink;

	// ---- Identity ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast")
	FText BeastName = NSLOCTEXT("SG", "BeastName", "Rougarou");

	// Where the beast stands, relative to the hero's feet and facing (X forward, Y right).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast")
	FVector HomeOffset = FVector(-160.0, -170.0, 0.0);

	// ---- Animations (played by USGClipAnimInstance; additive clips layer over the current one) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	// Played while rising (a roar or power-up reads well).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> SummonAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> AttackAnimation;

	// When the blow lands, measured from the start of AttackAnimation.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0", Units = "s"))
	float AttackAnimationImpactSeconds = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> HitReactAnimation;

	// Played each time the beast blocks a parried blow. Placeholder (Rampage KnockBack) until a real
	// parry/cover animation is made on the animation side track.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> CoverAnimation;

	// ---- Cover (parry) ----

	// How far in front of the hero, toward the attacker, the beast stands when it blocks.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float CoverDistance = 140.0f;

	// The step in: short, so the block reads as a reaction to the blow.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0.01", Units = "s"))
	float CoverStepSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0.01", Units = "s"))
	float CoverReturnSeconds = 0.35f;

	// ---- Summon / dismiss ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (ClampMin = "0.05", Units = "s"))
	float SummonSeconds = 1.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (ClampMin = "0.05", Units = "s"))
	float DismissSeconds = 1.0f;

	// How far below the floor the beast starts (should exceed its height so nothing pokes through).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (ClampMin = "0", Units = "cm"))
	float SinkDepth = 320.0f;

	// Optional one-shot effect at the beast's feet when it erupts.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	TObjectPtr<UNiagaraSystem> EruptionSystem;

	// ---- Attack (leap over/past the hero at the target) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.05", Units = "s"))
	float LeapSeconds = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.05", Units = "s"))
	float ReturnSeconds = 0.4f;

	// Peak height of the leap arc.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float LeapHeight = 180.0f;

	// The beast stops this far short of the target's centre.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackStandoff = 200.0f;

	// ---- Shadow look ----

	// Overlay material with scalar parameters ShadowLineZ, ShadowFade, ShadowStrength.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow")
	TObjectPtr<UMaterialInterface> ShadowOverlayMaterial;

	// When Present, the body is fully shadow at the floor and fully itself this high above it.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow", meta = (ClampMin = "0", Units = "cm"))
	float ShadowBlendHeight = 70.0f;

	// Height of the dark-to-clear gradient around ShadowLineZ.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow", meta = (ClampMin = "1", Units = "cm"))
	float ShadowFade = 90.0f;

	// Roughly the beast's height: the shadow line starts this far above the floor while summoning.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow", meta = (ClampMin = "0", Units = "cm"))
	float SilhouetteHeight = 330.0f;

	// Deferred decal material with a scalar parameter Opacity.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow")
	TObjectPtr<UMaterialInterface> ShadowPoolMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow", meta = (ClampMin = "1", Units = "cm"))
	float BeastPoolRadius = 230.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow", meta = (ClampMin = "1", Units = "cm"))
	float HeroPoolRadius = 110.0f;

	// ---- Shadow link (hero's shadow -> beast's shadow) ----

	// Deferred decal material with a scalar parameter Opacity; UV.x runs along the link.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow Link")
	TObjectPtr<UMaterialInterface> ShadowLinkMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow Link", meta = (ClampMin = "1", Units = "cm"))
	float ShadowLinkWidth = 110.0f;

	// How far each end reaches into its pool, so the link and the pools read as one shadow.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shadow Link", meta = (ClampMin = "0", Units = "cm"))
	float ShadowLinkOverlap = 60.0f;

private:
	enum class EAttackPhase : uint8 { None, Leaping, Striking, Returning };
	enum class ECoverPhase : uint8 { None, Stepping, Holding, Returning };

	void SetVisible(bool bVisible);
	void UpdatePresentation(float Emergence);
	void UpdateShadowLink(float FloorZ);
	void UpdateAttack(float DeltaSeconds);
	void UpdateCover(float DeltaSeconds);
	float PlayOneShot(UAnimationAsset* Animation);
	void ReturnToIdle();
	FVector GetHeroFeet() const;

	TWeakObjectPtr<ASGHeroCharacter> Hero;
	ESGBeastState State = ESGBeastState::Hidden;
	float StateElapsed = 0.0f;

	FTransform MeshBaseRelative;
	FVector HomeLocation = FVector::ZeroVector;
	FRotator HomeRotation = FRotator::ZeroRotator;

	EAttackPhase AttackPhase = EAttackPhase::None;
	float AttackElapsed = 0.0f;
	float StrikeSeconds = 0.0f;
	FVector LeapTarget = FVector::ZeroVector;
	FRotator LeapRotation = FRotator::ZeroRotator;

	ECoverPhase CoverPhase = ECoverPhase::None;
	float CoverElapsed = 0.0f;
	FVector CoverFrom = FVector::ZeroVector;
	FRotator CoverFromRotation = FRotator::ZeroRotator;
	FVector CoverSpot = FVector::ZeroVector;
	FRotator CoverRotation = FRotator::ZeroRotator;

	UPROPERTY() TObjectPtr<USGClipAnimInstance> ClipAnim;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> OverlayMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PoolMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LinkMID;

	FTimerHandle IdleTimer;
};
