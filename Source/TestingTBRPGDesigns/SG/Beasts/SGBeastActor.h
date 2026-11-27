#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SGBeastActor.generated.h"

class ASGHeroCharacter;
class UAnimationAsset;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class USGClipAnimInstance;
class USkeletalMeshComponent;
class USplineComponent;
class USplineMeshComponent;
class UStaticMesh;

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
 *  - Tether: a spline from the hero's feet to the beast's base, re-shaped every frame. Dark spline-mesh
 *    segments give it a body; a Dynamic Spline FX 2 Niagara system flows along the same spline.
 *    When the beast leaps to attack, the tether stretches and arcs higher with the distance.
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

	/** The hero (= the unit) was hit: the beast flinches. */
	void PlayHitReaction();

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

	// World-space spline (absolute transform at the origin, so local == world) re-shaped every frame.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USplineComponent> TetherSpline;

	// Dynamic Spline FX 2 system; its Spline data interface reads TetherSpline (its attach parent).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> TetherFX;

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

	// ---- Tether ----

	// Mesh bent along the spline for each segment (the engine cylinder: 100 cm wide, 100 cm along Z).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether")
	TObjectPtr<UStaticMesh> TetherMesh;

	// Translucent material with a scalar parameter Opacity.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether")
	TObjectPtr<UMaterialInterface> TetherMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (ClampMin = "1", ClampMax = "32"))
	int32 TetherSegments = 10;

	// Thickness at the hero end and at the beast end.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (ClampMin = "0", Units = "cm"))
	float TetherWidthAtHero = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (ClampMin = "0", Units = "cm"))
	float TetherWidthAtBeast = 26.0f;

	// Arc height = distance x this, capped at TetherMaxArc. The stretch reads as the arc grows.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (ClampMin = "0"))
	float TetherArcPerDistance = 0.18f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (ClampMin = "0", Units = "cm"))
	float TetherMaxArc = 220.0f;

	// The tether attaches this high above each end's floor point (the beast end: its hips, roughly).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (Units = "cm"))
	float TetherHeroEndHeight = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tether", meta = (Units = "cm"))
	float TetherBeastEndHeight = 60.0f;

private:
	enum class EAttackPhase : uint8 { None, Leaping, Striking, Returning };

	void SetVisible(bool bVisible);
	void UpdatePresentation(float Emergence);
	void UpdateTether(float Opacity);
	void UpdateAttack(float DeltaSeconds);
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

	UPROPERTY() TObjectPtr<USGClipAnimInstance> ClipAnim;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> OverlayMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PoolMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TetherMID;
	UPROPERTY() TArray<TObjectPtr<USplineMeshComponent>> TetherPieces;

	FTimerHandle IdleTimer;
};
