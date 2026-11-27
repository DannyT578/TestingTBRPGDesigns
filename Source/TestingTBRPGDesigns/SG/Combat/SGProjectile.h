#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SG/Combat/SGReactionHandler.h"
#include "SGProjectile.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class ASGProjectile;

DECLARE_DELEGATE_OneParam(FSGProjectileEvent, ASGProjectile*);

/**
 * A shot that flies at its target and carries its own reaction window (M5, owner request 2026-11-27):
 * the parry window opens when the shot is WindowSeconds from arriving and the hit resolves when it
 * arrives. So for ranged attacks the projectile, not the animation, is the cue you parry.
 *
 * It only flies and reports; the attack ability that fired it decides the outcome (through the target's
 * USGReactionComponent) and then calls Resolve(): a parried shot is batted back at the shooter, a hit
 * bursts on the target.
 *
 * Subclass in Blueprint for the look (BP_SGProjectile_Orb: Mixed Magic VFX "Dark Solo" orb).
 */
UCLASS(Blueprintable)
class TESTINGTBRPGDESIGNS_API ASGProjectile : public AActor
{
	GENERATED_BODY()

public:
	ASGProjectile();

	/** Starts flying at Target. Speed in cm/s; the window opens WindowSeconds before arrival. */
	void Launch(AActor* InTarget, const FSGHitSpec& InHit, float InSpeed, float InWindowSeconds);

	/**
	 * The hit has been decided. Deflected = fly back toward DeflectTo and burst on it, dealing ReflectDamage
	 * (exact amount, 0 = none) to it; otherwise burst here.
	 */
	void Resolve(bool bDeflected, AActor* DeflectTo, float ReflectDamage = 0.0f);

	const FSGHitSpec& GetHit() const { return Hit; }
	float GetWindowSeconds() const { return WindowSeconds; }

	FSGProjectileEvent OnWindowOpen;  // the target may react from now on
	FSGProjectileEvent OnArrived;     // the shot reached its target: resolve the hit now
	FSGProjectileEvent OnFinished;    // the shot is gone (burst on the target, or back on its shooter)

	virtual void Tick(float DeltaSeconds) override;

#if WITH_EDITOR
	/** Content tooling only (the combat content commandlet sets up BP_SGProjectile_Orb's defaults). */
	void SetVisuals(UNiagaraSystem* InTrail, UNiagaraSystem* InImpact, UNiagaraSystem* InDeflect)
	{
		TrailSystem = InTrail;
		ImpactSystem = InImpact;
		DeflectSystem = InDeflect;
	}
#endif

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	// The orb itself (a looping Niagara system that moves with the actor).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> Trail;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraSystem> TrailSystem;

	// Burst where the shot lands on the target.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraSystem> ImpactSystem;

	// Burst where a parried shot ends (back near the shooter).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraSystem> DeflectSystem;

	// Aim this high above the target's capsule centre (chest rather than belly).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (Units = "cm"))
	float AimHeight = 30.0f;

	// How long a parried shot flies back before it bursts.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.05", Units = "s"))
	float DeflectSeconds = 0.35f;

	// Safety net: a shot that hasn't arrived by now (target gone) resolves anyway.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.5", Units = "s"))
	float MaxFlightSeconds = 6.0f;

private:
	enum class EPhase : uint8 { Idle, Flying, Deflected, Done };

	FVector GetAimPoint() const;
	void Burst(UNiagaraSystem* System);

	EPhase Phase = EPhase::Idle;
	TWeakObjectPtr<AActor> Target;
	FSGHitSpec Hit;
	float Speed = 1200.0f;
	float WindowSeconds = 0.3f;
	float FlightSeconds = 0.0f;
	bool bWindowOpened = false;
	FVector DeflectVelocity = FVector::ZeroVector;
	TWeakObjectPtr<AActor> DeflectTarget;
	float ReflectDamage = 0.0f;
};
