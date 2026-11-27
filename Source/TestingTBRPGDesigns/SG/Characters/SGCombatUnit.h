#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "SG/Data/SGUnitStats.h"
#include "SGCombatUnit.generated.h"

class UAbilitySystemComponent;
class UAnimMontage;
class UGameplayAbility;
class USGAttributeSet;
class USGAimRingConfig;

/**
 * Base class for everything that fights: the hero (+ its beast) and every enemy.
 *
 * Owns exactly ONE AbilitySystemComponent (ASC) and ONE USGAttributeSet - the Bible's
 * "one ASC per combat unit". The hero's beast (M3) is a separate visual actor that reads this
 * unit's ASC; it never gets its own.
 *
 * Why the ASC lives on the pawn (not the PlayerState, as many multiplayer samples do): this is
 * single-player and combat units don't respawn as new pawns, so the pawn is the simplest owner.
 *
 * Also defines how a unit LOOKS while acting (attack presentation, hit reaction, death). Abilities
 * call these hooks; subclasses decide what they mean (hero lunges, minions play animations).
 *
 * Abstract: you never place a bare "combat unit", only a hero or an enemy.
 */
UCLASS(Abstract)
class TESTINGTBRPGDESIGNS_API ASGCombatUnit : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ASGCombatUnit();

	// IAbilitySystemInterface - how GAS (and debug tools like showdebug) find this unit's ASC.
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Combat")
	const USGAttributeSet* GetAttributes() const { return Attributes; }

	/**
	 * Sets every attribute from authored stats at a given level. Health and Spirit start full / empty.
	 * Called once when the unit enters play (hero: BeginPlay; enemies: when spawned from a formation).
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void InitializeStats(const FSGUnitStats& BaseStats, const FSGUnitStats& GrowthPerLevel, int32 Level);

	/** Name shown in the battle UI. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	virtual FText GetUnitDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const;

	/** Adds State.Dead and plays the death presentation. Called by the battle flow at 0 HP. */
	void MarkDead();

	/** Removes State.Dead (battle retry). */
	void ClearDead();

	// ---- Presentation hooks (called by abilities) ----

	/** Starts this unit's attack look toward Target. Outputs when the hit lands and when the action is over. */
	virtual void BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds);
	virtual void EndAttackPresentation();
	virtual void PlayHitReaction() {}
	virtual void PlayDeath() {}

	/**
	 * The attack as a montage with reaction windows (M5). Null = the timed presentation above
	 * (BeginAttackPresentation + one hit at its impact time), which has no windows.
	 */
	virtual UAnimMontage* GetAttackMontage() const { return nullptr; }

	/** The aim ring this unit's attacks use (M4). Null = attacks need no input (enemies). */
	virtual const USGAimRingConfig* GetAimRingConfig() const { return nullptr; }

	/** Actors that freeze in hitstop when this unit lands a hit (itself; the hero adds its beast). */
	virtual void GetStrikingActors(TArray<AActor*>& OutActors) { OutActors.Add(this); }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	// Created as a subobject so the ASC discovers and registers it automatically.
	UPROPERTY()
	TObjectPtr<USGAttributeSet> Attributes;

	// Abilities granted when the unit enters play (every unit can at least Attack).
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;

	// Default attack timing for units without an attack animation (e.g. the hero's lunge).
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Presentation", meta = (ClampMin = "0", Units = "s"))
	float AttackImpactSeconds = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Presentation", meta = (ClampMin = "0", Units = "s"))
	float AttackTotalSeconds = 0.7f;

	// How far the unit steps toward its target when attacking (0 = stays put). Greybox stand-in for animation.
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Presentation", meta = (ClampMin = "0", Units = "cm"))
	float LungeDistance = 0.0f;

private:
	FVector AttackStartLocation = FVector::ZeroVector;
	bool bLunging = false;
};
