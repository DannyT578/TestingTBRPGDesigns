#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "SGAttackAbility.generated.h"

class UAnimMontage;
class UGameplayEffect;
class ASGProjectile;
class USGReactionComponent;
struct FSGHitSpec;

/**
 * A basic attack, as a GameplayAbility (Bible: actions = GameplayAbilities).
 *
 * Triggered by the gameplay event Event.Action.Attack (payload Target = victim) rather than
 * TryActivateAbility, because events carry the target with them - the battle flow just says
 * "attack THIS" and every unit's attack ability (hero or enemy) handles it the same way.
 *
 *   activate -> unit starts its attack presentation (lunge / animation)
 *   -> WaitDelay(impact) -> roll crit from Luck, apply DamageEffect to target, target flinches
 *   -> WaitDelay(rest) -> presentation ends -> EndAbility (the battle flow listens for this)
 *
 * Aim ring (M4): the battle flow runs the ring BEFORE sending the event, and the event carries the
 * result: EventMagnitude = aim damage multiplier, InstigatorTags = AimGrade.* (absent for enemies).
 * The ability folds the multiplier into Data.DamageMultiplier and plays the grade's hit feel.
 *
 * Montage attacks (M5): if the attacker has an attack montage (enemies), the ability plays it with
 * PlayMontageAndWait and listens for Event.Reaction.* (WaitGameplayEvent). Each reaction window on the
 * montage is one hit:
 *   window opens  -> the target's USGReactionComponent opens a window (the player may parry now)
 *   window closes -> the component says what happens (negated?) -> damage x the window's DamageScale
 *   montage done  -> the component judges Perfect Defense -> EndAbility
 * Many hits, one ability activation, one turn: a combo is ONE action with several reaction windows.
 *
 * Projectiles (M5): a USGProjectileNotify on the montage sends Event.Attack.FireProjectile; the ability
 * spawns the shot at the muzzle and flies it at the target. The SHOT opens and closes the window (as it
 * nears and reaches the target), and the ability waits for every shot in flight before it ends.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGAttackAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	USGAttackAbility();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	// The effect applied on impact (damage). A GE_ Blueprint subclass can replace it per unit type.
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TSubclassOf<UGameplayEffect> DamageEffect;

private:
	// Timed path (hero, enemies without a montage): one hit at the presentation's impact time.
	UFUNCTION() void HandleImpact();
	UFUNCTION() void HandleRecovered();

	// Montage path (M5).
	void StartMontageAttack(UAnimMontage* Montage);
	UFUNCTION() void HandleReactionEvent(FGameplayEventData Payload);
	UFUNCTION() void HandleFireProjectile(FGameplayEventData Payload);
	UFUNCTION() void HandleMontageFinished();
	void HandleProjectileWindowOpen(ASGProjectile* Projectile);
	void HandleProjectileArrived(ASGProjectile* Projectile);
	void HandleProjectileFinished(ASGProjectile* Projectile);
	/** One hit resolves: ask the target's reactions, then apply the damage unless negated. Returns the outcome. */
	struct FSGHitOutcome ResolveHit(const FSGHitSpec& Hit);

	/** What Hit would deal to the target before variance and crits (the formula of USGDamageExecution). */
	float EstimateHitDamage(const FSGHitSpec& Hit) const;
	/** Montage done and no shot in flight: judge Perfect Defense and end. */
	void FinishMontageAttack();

	/** Applies one hit's damage (scaled) and the victim's flinch. Returns false if the target can't be hit. */
	bool ApplyHit(float DamageScale);

	UPROPERTY()
	TObjectPtr<AActor> Target;

	float RecoverSeconds = 0.0f;

	// The target's reaction component during a montage attack (null = the target can't react).
	TWeakObjectPtr<USGReactionComponent> TargetReactions;
	bool bMontageFinished = false;      // the montage itself has ended
	bool bAttackFinished = false;       // ...and every projectile has resolved: the ability is ending
	TArray<TWeakObjectPtr<ASGProjectile>> ProjectilesInFlight;

	// From the trigger event (see class comment). Defaults = no ring: plain hit, no extra feel.
	float AimMultiplier = 1.0f;
	FGameplayTag AimGrade;
};
