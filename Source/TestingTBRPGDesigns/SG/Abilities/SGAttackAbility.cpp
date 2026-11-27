#include "SG/Abilities/SGAttackAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGDamageEffect.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

USGAttackAbility::USGAttackAbility()
{
	// One instance per unit, reused every turn; it holds per-activation state (Target) between tasks.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	DamageEffect = USGDamageEffect::StaticClass();

	// Fire this ability whenever the owner receives Event.Action.Attack.
	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = SGTags::Event_Action_Attack;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);

	// A dead unit can't attack (the tag is added by the battle flow at 0 HP).
	ActivationBlockedTags.AddTag(SGTags::State_Dead);
}

void USGAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ASGCombatUnit* Attacker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	Target = TriggerEventData ? const_cast<AActor*>(TriggerEventData->Target.Get()) : nullptr;
	if (!Attacker || !Target || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogSG, Warning, TEXT("Attack ability on %s activated without a valid target; ending."), *GetNameSafe(Attacker));
		EndAbility(Handle, ActorInfo, ActivationInfo, false, /*bWasCancelled*/ true);
		return;
	}

	float ImpactSeconds = 0.0f;
	float TotalSeconds = 0.0f;
	Attacker->BeginAttackPresentation(Target, ImpactSeconds, TotalSeconds);
	RecoverSeconds = FMath::Max(TotalSeconds - ImpactSeconds, 0.0f);

	// AbilityTasks are the GAS way to wait inside an ability: they end automatically with it.
	UAbilityTask_WaitDelay* WaitImpact = UAbilityTask_WaitDelay::WaitDelay(this, ImpactSeconds);
	WaitImpact->OnFinish.AddDynamic(this, &USGAttackAbility::HandleImpact);
	WaitImpact->ReadyForActivation();
}

void USGAttackAbility::HandleImpact()
{
	const ASGCombatUnit* Attacker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();

	// Crit roll uses the ATTACKER's Luck (owner answer A8). Rolled here, not in the execution,
	// so the result can travel on the spec (Data.Critical) and the UI can show "CRIT".
	const float Luck = Attacker && Attacker->GetAttributes() ? Attacker->GetAttributes()->GetLuck() : 0.0f;
	const bool bCritical = FMath::FRand() < Luck * Settings->CritChancePerLuck;

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(DamageEffect, GetAbilityLevel());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_DamageMultiplier, bCritical ? Settings->CritMultiplier : 1.0f);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Critical, bCritical ? 1.0f : 0.0f);
		ApplyGameplayEffectSpecToTarget(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(),
			Spec, UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(Target));
	}

	if (ASGCombatUnit* Victim = Cast<ASGCombatUnit>(Target))
	{
		if (!Victim->IsDead())
		{
			Victim->PlayHitReaction();
		}
	}

	UAbilityTask_WaitDelay* WaitRecover = UAbilityTask_WaitDelay::WaitDelay(this, RecoverSeconds);
	WaitRecover->OnFinish.AddDynamic(this, &USGAttackAbility::HandleRecovered);
	WaitRecover->ReadyForActivation();
}

void USGAttackAbility::HandleRecovered()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
}

void USGAttackAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ASGCombatUnit* Attacker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo()))
	{
		Attacker->EndAttackPresentation();
	}
	Target = nullptr;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
