#include "SG/Abilities/SGSkillAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Components/CapsuleComponent.h"
#include "NiagaraComponent.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGDamageEffect.h"
#include "SG/Abilities/SGSpiritGainEffect.h"
#include "SG/Abilities/SGStatEffects.h"
#include "SG/Battle/SGBattleSubsystem.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Characters/SGHeroCharacter.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Combat/SGImpactFeedback.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"
#include "SG/Progression/SGSkillDefinition.h"

USGSkillAbility::USGSkillAbility()
{
	// One instance per granted spec (= per skill), reused every use.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	ActivationBlockedTags.AddTag(SGTags::State_Dead);
	// No AbilityTriggers: the battle flow runs a SPECIFIC spec with TriggerAbilityFromGameplayEvent, so the
	// event only reaches the skill that was picked (a trigger tag would fire every granted skill at once).
}

const USGSkillDefinition* USGSkillAbility::GetSkill(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo)
{
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayAbilitySpec* Spec = ASC ? ASC->FindAbilitySpecFromHandle(Handle) : nullptr;
	return Spec ? Cast<USGSkillDefinition>(Spec->SourceObject.Get()) : nullptr;
}

bool USGSkillAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const USGSkillDefinition* Def = GetSkill(Handle, ActorInfo);
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (!Def || !ASC)
	{
		return false;
	}
	return ASC->GetNumericAttribute(USGAttributeSet::GetSpiritAttribute()) + KINDA_SMALL_NUMBER >= Def->SpiritCost;
}

void USGSkillAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	const USGSkillDefinition* Def = GetSkill(Handle, ActorInfo);
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (!Def || !ASC || Def->SpiritCost <= 0.0f)
	{
		return;
	}
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(USGSpiritGainEffect::StaticClass(), 1.0f, ASC->MakeEffectContext());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_SpiritGain, -Def->SpiritCost);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void USGSkillAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Skill = GetSkill(Handle, ActorInfo);
	ASGHeroCharacter* Hero = Cast<ASGHeroCharacter>(GetAvatarActorFromActorInfo());
	Targets.Reset();
	if (TriggerEventData)
	{
		for (AActor* Actor : UAbilitySystemBlueprintLibrary::GetActorsFromTargetData(TriggerEventData->TargetData, 0))
		{
			if (Actor)
			{
				Targets.Add(Actor);
			}
		}
	}
	if (!Skill || !Hero || Targets.Num() == 0 || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogSG, Warning, TEXT("Skill %s could not start (targets %d)."), *GetNameSafe(Skill), Targets.Num());
		EndAbility(Handle, ActorInfo, ActivationInfo, false, /*bWasCancelled*/ true);
		return;
	}

	AimMultiplier = TriggerEventData && TriggerEventData->EventMagnitude > 0.0f ? TriggerEventData->EventMagnitude : 1.0f;
	AimGrade = FGameplayTag();
	const FGameplayTag Grades[] = { SGTags::AimGrade_Perfect, SGTags::AimGrade_Good, SGTags::AimGrade_Miss };
	for (const FGameplayTag& Grade : Grades)
	{
		if (TriggerEventData && TriggerEventData->InstigatorTags.HasTagExact(Grade))
		{
			AimGrade = Grade;
		}
	}

	float ImpactSeconds = 0.0f;
	float TotalSeconds = 0.0f;
	if (Skill->Effect == ESGSkillEffect::Damage)
	{
		// The beast leaps at the middle target; an all-enemy skill lands on everyone at that moment.
		Hero->BeginAttackPresentation(Targets[Targets.Num() / 2], ImpactSeconds, TotalSeconds);
	}
	else
	{
		Hero->BeginSupportPresentation(Skill->BeastAnimation, ImpactSeconds, TotalSeconds);
	}
	RecoverSeconds = FMath::Max(TotalSeconds - ImpactSeconds, 0.0f);
	UE_LOG(LogSG, Log, TEXT("Skill %s (%d target(s), aim x%.2f, cost %.0f SR)"), *Skill->GetName(), Targets.Num(), AimMultiplier, Skill->SpiritCost);

	UAbilityTask_WaitDelay* WaitImpact = UAbilityTask_WaitDelay::WaitDelay(this, ImpactSeconds);
	WaitImpact->OnFinish.AddDynamic(this, &USGSkillAbility::HandleImpact);
	WaitImpact->ReadyForActivation();
}

void USGSkillAbility::HandleImpact()
{
	switch (Skill->Effect)
	{
	case ESGSkillEffect::Damage: ApplyDamage(); break;
	case ESGSkillEffect::Heal:   ApplyHeal();   break;
	case ESGSkillEffect::Buff:   ApplyBuff();   break;
	}
	UAbilityTask_WaitDelay* WaitRecover = UAbilityTask_WaitDelay::WaitDelay(this, RecoverSeconds);
	WaitRecover->OnFinish.AddDynamic(this, &USGSkillAbility::HandleRecovered);
	WaitRecover->ReadyForActivation();
}

void USGSkillAbility::ApplyDamage()
{
	ASGCombatUnit* Striker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	const float Luck = Striker && Striker->GetAttributes() ? Striker->GetAttributes()->GetLuck() : 0.0f;
	TArray<AActor*> Frozen;
	if (Striker)
	{
		Striker->GetStrikingActors(Frozen);
	}
	for (AActor* Target : Targets)
	{
		ASGCombatUnit* Victim = Cast<ASGCombatUnit>(Target);
		if (!Victim || Victim->IsDead())
		{
			continue;
		}
		const bool bCritical = FMath::FRand() < Luck * Settings->CritChancePerLuck;
		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(USGDamageEffect::StaticClass(), GetAbilityLevel());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(SGTags::Data_DamageMultiplier,
				Skill->DamageMultiplier * AimMultiplier * (bCritical ? Settings->CritMultiplier : 1.0f));
			Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Critical, bCritical ? 1.0f : 0.0f);
			ApplyGameplayEffectSpecToTarget(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(),
				Spec, UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(Victim));
		}
		if (!Victim->IsDead())
		{
			Victim->PlayHitReaction();
		}
		SpawnImpactEffect(Victim);
		Frozen.Add(Victim);
	}
	// Same hit feel as an Attack of the same aim grade.
	const USGAimRingConfig* Ring = Skill->AimRing ? Skill->AimRing.Get() : (Striker ? Striker->GetAimRingConfig() : nullptr);
	if (Ring && AimGrade.IsValid())
	{
		const ESGAimGrade Grade = AimGrade == SGTags::AimGrade_Perfect ? ESGAimGrade::Perfect
			: (AimGrade == SGTags::AimGrade_Good ? ESGAimGrade::Good : ESGAimGrade::Miss);
		SGImpactFeedback::Play(this, Frozen, Ring->GetTuning(Grade));
	}
}

void USGSkillAbility::ApplyHeal()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const float MaxHealth = ASC->GetNumericAttribute(USGAttributeSet::GetMaxHealthAttribute());
	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(USGHealEffect::StaticClass(), GetAbilityLevel());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Heal, FMath::RoundToFloat(MaxHealth * Skill->HealFraction));
		ApplyGameplayEffectSpecToOwner(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), Spec);
	}
	SpawnImpactEffect(GetAvatarActorFromActorInfo());
}

void USGSkillAbility::ApplyBuff()
{
	TSubclassOf<UGameplayEffect> EffectClass;
	switch (Skill->BuffStat)
	{
	case ESGBuffStat::Attack:  EffectClass = USGBuffAttackEffect::StaticClass(); break;
	case ESGBuffStat::Defense: EffectClass = USGBuffDefenseEffect::StaticClass(); break;
	case ESGBuffStat::Speed:   EffectClass = USGBuffSpeedEffect::StaticClass(); break;
	}
	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(EffectClass, GetAbilityLevel());
	if (!Spec.IsValid())
	{
		return;
	}
	Spec.Data->SetSetByCallerMagnitude(SGTags::Data_BuffMagnitude, Skill->BuffAmount);
	const FActiveGameplayEffectHandle Active = ApplyGameplayEffectSpecToOwner(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(),
		GetCurrentActivationInfo(), Spec);
	// The buff's look stays on the hero exactly as long as the buff (the battle stops it, max 2 turns).
	UNiagaraComponent* Aura = SpawnImpactEffect(GetAvatarActorFromActorInfo(), /*bAura*/ true);
	// GE durations are seconds; the battle flow counts the owner's TURNS and removes it (see USGStatBuffEffect).
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->RegisterTimedBuff(Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo()), Active, Skill->BuffTurns, Skill->DisplayName, Aura);
	}
}

UNiagaraComponent* USGSkillAbility::SpawnImpactEffect(const AActor* At, bool bAura) const
{
	if (!Skill->ImpactEffect || !At)
	{
		return nullptr;
	}
	FVector Location = At->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(At))
	{
		Location.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); // at the feet
	}
	// Through the battle so it always ends: a burst is cut after MaxEffectSeconds; an aura follows the
	// hero until its buff wears off. Either way the battle removes it when the fight ends.
	return USGBattleSubsystem::SpawnEffect(this, Skill->ImpactEffect, Location, FRotator::ZeroRotator,
		bAura ? At->GetRootComponent() : nullptr, bAura ? 0.0f : -1.0f);
}

void USGSkillAbility::HandleRecovered()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
}

void USGSkillAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ASGCombatUnit* Unit = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo()))
	{
		Unit->EndAttackPresentation();
	}
	Targets.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
