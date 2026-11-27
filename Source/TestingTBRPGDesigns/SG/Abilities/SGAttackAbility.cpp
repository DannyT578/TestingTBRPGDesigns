#include "SG/Abilities/SGAttackAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGDamageEffect.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Combat/SGImpactFeedback.h"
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

	// The event's magnitude is 0 when a sender doesn't set it, so only a positive value counts.
	AimMultiplier = TriggerEventData->EventMagnitude > 0.0f ? TriggerEventData->EventMagnitude : 1.0f;
	AimGrade = FGameplayTag();
	const FGameplayTag Grades[] = { SGTags::AimGrade_Perfect, SGTags::AimGrade_Good, SGTags::AimGrade_Miss };
	for (const FGameplayTag& Grade : Grades)
	{
		if (TriggerEventData->InstigatorTags.HasTagExact(Grade))
		{
			AimGrade = Grade;
		}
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
		const float CritMultiplier = bCritical ? Settings->CritMultiplier : 1.0f;
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_DamageMultiplier, CritMultiplier * AimMultiplier);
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

	// Hit feel for the aim grade, after the hit reaction started, so the hitstop freezes the victim
	// mid-flinch (that frozen frame is what sells the impact).
	ASGCombatUnit* Striker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	const USGAimRingConfig* Ring = Striker ? Striker->GetAimRingConfig() : nullptr;
	if (Ring && AimGrade.IsValid())
	{
		const ESGAimGrade Grade = AimGrade == SGTags::AimGrade_Perfect ? ESGAimGrade::Perfect
			: (AimGrade == SGTags::AimGrade_Good ? ESGAimGrade::Good : ESGAimGrade::Miss);
		TArray<AActor*> Frozen;
		Striker->GetStrikingActors(Frozen);
		Frozen.Add(Target);
		SGImpactFeedback::Play(this, Frozen, Ring->GetTuning(Grade));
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
