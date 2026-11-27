#pragma once

#include "CoreMinimal.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SGEnemyUnit.generated.h"

class UAnimationAsset;
class USGClipAnimInstance;
class USGEnemyDefinition;

/**
 * An enemy IN BATTLE: a combat unit spawned from one formation slot (definition + level).
 *
 * Separate from ASGEncounter (the free-roam enemy you touch): the encounter is only a doorway
 * into a battle and may look nothing like what spawns (decision 0003).
 * Has no controller: the battle flow tells it when to act, so it needs no AI brain.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGEnemyUnit : public ASGCombatUnit
{
	GENERATED_BODY()

public:
	ASGEnemyUnit();

	/** Applies the definition's visuals and its stats at Level. Call right after spawning. */
	void InitFromDefinition(const USGEnemyDefinition* InDefinition, int32 InLevel);

	UFUNCTION(BlueprintPure, Category = "Enemy")
	const USGEnemyDefinition* GetDefinition() const { return Definition; }

	// Not "GetLevel": AActor::GetLevel() already exists and returns the world level (map) the actor is in.
	UFUNCTION(BlueprintPure, Category = "Enemy")
	int32 GetUnitLevel() const { return UnitLevel; }

	virtual FText GetUnitDisplayName() const override;
	virtual void BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds) override;
	virtual void EndAttackPresentation() override;
	virtual void PlayHitReaction() override;
	virtual void PlayDeath() override;
	virtual UAnimMontage* GetAttackMontage() const override;

	/** Picks this turn's attack by weight from the current phase's list (M7). Returns its name. */
	FText ChooseAttack();

	/**
	 * Boss phases (M7): enters the next phase if health has fallen to its threshold.
	 * Returns the phase's announcement, or empty if nothing changed.
	 */
	FText TryEnterNextPhase();

	bool IsBoss() const;

private:
	/** Plays a one-shot clip, then returns to the idle loop (unless dead). Returns the clip length. */
	float PlayOneShot(UAnimationAsset* Animation);
	void ReturnToIdle();

	UPROPERTY()
	TObjectPtr<const USGEnemyDefinition> Definition;

	// Set when the definition has no Anim Blueprint (the Paragon minions): plays clips + additive reactions.
	UPROPERTY(Transient)
	TObjectPtr<USGClipAnimInstance> ClipAnim;

	int32 UnitLevel = 1;
	FTimerHandle IdleTimer;

	int32 PhaseIndex = INDEX_NONE; // INDEX_NONE = base form
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> ChosenAttack;
};
