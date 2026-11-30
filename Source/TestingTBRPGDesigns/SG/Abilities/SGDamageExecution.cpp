#include "SG/Abilities/SGDamageExecution.h"

#include "AbilitySystemComponent.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGUserSettings.h"
#include "SG/Characters/SGHeroCharacter.h"

namespace
{
	// "Capture definitions" tell GAS which attributes the formula reads, from which side, and whether
	// to snapshot them when the spec is created (true) or read them live at application (false).
	struct FSGDamageStatics
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(Attack);
		DECLARE_ATTRIBUTE_CAPTUREDEF(Defense);

		FSGDamageStatics()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(USGAttributeSet, Attack, Source, /*bSnapshot*/ true);
			DEFINE_ATTRIBUTE_CAPTUREDEF(USGAttributeSet, Defense, Target, /*bSnapshot*/ false);
		}
	};

	const FSGDamageStatics& DamageStatics()
	{
		static FSGDamageStatics Statics;
		return Statics;
	}
}

USGDamageExecution::USGDamageExecution()
{
	RelevantAttributesToCapture.Add(DamageStatics().AttackDef);
	RelevantAttributesToCapture.Add(DamageStatics().DefenseDef);
}

void USGDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Attack = 0.0f;
	float Defense = 0.0f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().AttackDef, EvalParams, Attack);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().DefenseDef, EvalParams, Defense);

	// A precomputed amount (a parried shot returning to its shooter) skips the formula: it was already
	// worked out against the hero it was meant for.
	const float Flat = Spec.GetSetByCallerMagnitude(SGTags::Data_FlatDamage, /*WarnIfNotFound*/ false, /*Default*/ -1.0f);
	if (Flat >= 0.0f)
	{
		OutExecutionOutput.AddOutputModifier(
			FGameplayModifierEvaluatedData(USGAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, -Flat));
		return;
	}

	const float Multiplier = Spec.GetSetByCallerMagnitude(SGTags::Data_DamageMultiplier, /*WarnIfNotFound*/ false, /*Default*/ 1.0f);
	const float Variance = FMath::FRandRange(1.0f - Settings->DamageVariance, 1.0f + Settings->DamageVariance);
	// Difficulty (player setting): scales damage taken by the hero and dealt to enemies.
	const UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
	const AActor* TargetActor = TargetASC ? TargetASC->GetAvatarActor() : nullptr;
	const float DifficultyScale = Cast<ASGHeroCharacter>(TargetActor)
		? USGUserSettings::DamageToHeroScale(TargetActor) : USGUserSettings::DamageToEnemyScale(TargetActor);
	const float Raw = (Attack - Defense * Settings->DefenseWeight) * Variance * Multiplier * DifficultyScale;
	const float Damage = FMath::Max(Settings->MinimumDamage, FMath::RoundToFloat(Raw));

	// Damage is just a negative change to Health; USGAttributeSet clamps the result at 0.
	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(USGAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, -Damage));
}
