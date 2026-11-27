#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "SGAttackAbility.generated.h"

class UGameplayEffect;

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
 * The aim ring (M4) slots in before the impact and feeds Data.DamageMultiplier.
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
	UFUNCTION() void HandleImpact();
	UFUNCTION() void HandleRecovered();

	UPROPERTY()
	TObjectPtr<AActor> Target;

	float RecoverSeconds = 0.0f;
};
