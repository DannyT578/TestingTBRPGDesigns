#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "SGDamageExecution.generated.h"

/**
 * The damage formula, run whenever a damage GameplayEffect is applied:
 *
 *   damage = max(MinimumDamage, round((SourceAttack - TargetDefense * DefenseWeight) * variance * multiplier))
 *
 * Why an Execution Calculation (not a simple modifier): it reads attributes from BOTH sides
 * (attacker's Attack, defender's Defense) at the moment of the hit. Modifiers can't combine two units.
 * Tunables (DefenseWeight, variance, minimum) live in Project Settings > Shadowbound Gulf Battle.
 * "multiplier" comes from the effect spec (SetByCaller Data.DamageMultiplier): crits now, aim-ring grade in M4.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	USGDamageExecution();

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
