#include "SG/Abilities/SGDamageEffect.h"

#include "SG/Abilities/SGDamageExecution.h"

USGDamageEffect::USGDamageEffect()
{
	// Instant = permanently changes the BASE value (damage isn't a buff that wears off).
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayEffectExecutionDefinition Execution;
	Execution.CalculationClass = USGDamageExecution::StaticClass();
	Executions.Add(Execution);
}
