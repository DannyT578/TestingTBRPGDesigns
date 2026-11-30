#include "SG/Abilities/SGAttackAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGDamageEffect.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Combat/SGImpactFeedback.h"
#include "SG/Combat/SGReactionComponent.h"
#include "SG/Combat/SGReactionWindowNotifyState.h"
#include "SG/Combat/SGProjectile.h"
#include "SG/Combat/SGProjectileNotify.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"
#include "SG/Core/SGUserSettings.h"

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

	if (UAnimMontage* Montage = Attacker->GetAttackMontage())
	{
		StartMontageAttack(Montage);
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

bool USGAttackAbility::ApplyHit(float DamageScale)
{
	const ASGCombatUnit* Attacker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	ASGCombatUnit* Victim = Cast<ASGCombatUnit>(Target);
	if (Victim && Victim->IsDead())
	{
		return false; // a later hit of a combo after the target already fell
	}
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();

	// Crit roll uses the ATTACKER's Luck (owner answer A8). Rolled here, not in the execution,
	// so the result can travel on the spec (Data.Critical) and the UI can show "CRIT".
	const float Luck = Attacker && Attacker->GetAttributes() ? Attacker->GetAttributes()->GetLuck() : 0.0f;
	const bool bCritical = FMath::FRand() < Luck * Settings->CritChancePerLuck;

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(DamageEffect, GetAbilityLevel());
	if (Spec.IsValid())
	{
		const float CritMultiplier = bCritical ? Settings->CritMultiplier : 1.0f;
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_DamageMultiplier, CritMultiplier * AimMultiplier * DamageScale);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Critical, bCritical ? 1.0f : 0.0f);
		ApplyGameplayEffectSpecToTarget(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(),
			Spec, UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(Target));
	}

	if (Victim && !Victim->IsDead())
	{
		Victim->PlayHitReaction();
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

	return true;
}

void USGAttackAbility::HandleImpact()
{
	ApplyHit(1.0f);

	UAbilityTask_WaitDelay* WaitRecover = UAbilityTask_WaitDelay::WaitDelay(this, RecoverSeconds);
	WaitRecover->OnFinish.AddDynamic(this, &USGAttackAbility::HandleRecovered);
	WaitRecover->ReadyForActivation();
}

// =============================================================================================
// Montage path (M5): hits come from reaction windows authored on the montage
// =============================================================================================

void USGAttackAbility::StartMontageAttack(UAnimMontage* Montage)
{
	bMontageFinished = false;
	bAttackFinished = false;
	ProjectilesInFlight.Reset();
	TargetReactions = Target ? Target->FindComponentByClass<USGReactionComponent>() : nullptr;
	if (TargetReactions.IsValid())
	{
		TargetReactions->BeginIncomingAttack(GetAvatarActorFromActorInfo());
	}

	// Listen BEFORE the montage starts: a window at time 0 would otherwise open unheard.
	// OnlyMatchExact = false -> any child of Event.Reaction (WindowOpen, WindowClose).
	UAbilityTask_WaitGameplayEvent* WaitWindows = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, SGTags::Event_Reaction, /*OptionalExternalTarget*/ nullptr, /*OnlyTriggerOnce*/ false, /*OnlyMatchExact*/ false);
	WaitWindows->EventReceived.AddDynamic(this, &USGAttackAbility::HandleReactionEvent);
	WaitWindows->ReadyForActivation();

	UAbilityTask_WaitGameplayEvent* WaitShots = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, SGTags::Event_Attack_FireProjectile, nullptr, /*OnlyTriggerOnce*/ false, /*OnlyMatchExact*/ true);
	WaitShots->EventReceived.AddDynamic(this, &USGAttackAbility::HandleFireProjectile);
	WaitShots->ReadyForActivation();

	// PlayMontageAndWait plays on the ASC's avatar mesh and stops the montage if the ability ends early.
	// Completed (not BlendOut): the last window may close inside the blend-out, so wait for the very end.
	UAbilityTask_PlayMontageAndWait* Play = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage);
	Play->OnCompleted.AddDynamic(this, &USGAttackAbility::HandleMontageFinished);
	Play->OnInterrupted.AddDynamic(this, &USGAttackAbility::HandleMontageFinished);
	Play->OnCancelled.AddDynamic(this, &USGAttackAbility::HandleMontageFinished);
	Play->ReadyForActivation();
	UE_LOG(LogSG, Log, TEXT("%s attacks %s with montage %s (%.2fs)"), *GetNameSafe(GetAvatarActorFromActorInfo()),
		*GetNameSafe(Target), *Montage->GetName(), Montage->GetPlayLength());
}

FSGHitOutcome USGAttackAbility::ResolveHit(const FSGHitSpec& Hit)
{
	USGReactionComponent* Reactions = TargetReactions.Get();
	const FSGHitOutcome Outcome = Reactions ? Reactions->CloseWindow(Hit) : FSGHitOutcome();
	if (!Outcome.bNegated)
	{
		ApplyHit(Hit.DamageScale * Outcome.DamageMultiplier);
	}
	return Outcome;
}

float USGAttackAbility::EstimateHitDamage(const FSGHitSpec& Hit) const
{
	const ASGCombatUnit* Attacker = Cast<ASGCombatUnit>(GetAvatarActorFromActorInfo());
	const ASGCombatUnit* Victim = Cast<ASGCombatUnit>(Target);
	if (!Attacker || !Victim || !Attacker->GetAttributes() || !Victim->GetAttributes())
	{
		return 0.0f;
	}
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	const float Raw = (Attacker->GetAttributes()->GetAttack() - Victim->GetAttributes()->GetDefense() * Settings->DefenseWeight) * Hit.DamageScale;
	return FMath::Max(Settings->MinimumDamage, Raw);
}

void USGAttackAbility::HandleReactionEvent(FGameplayEventData Payload)
{
	const USGReactionWindowNotifyState* Window = Cast<USGReactionWindowNotifyState>(Payload.OptionalObject);
	if (!Window || bAttackFinished)
	{
		return;
	}
	if (Payload.EventTag == SGTags::Event_Reaction_WindowOpen)
	{
		if (USGReactionComponent* Reactions = TargetReactions.Get())
		{
			Reactions->OpenWindow(Window->MakeHitSpec(), Payload.EventMagnitude, GetAvatarActorFromActorInfo());
		}
		return;
	}
	if (Payload.EventTag == SGTags::Event_Reaction_WindowClose)
	{
		ResolveHit(Window->MakeHitSpec());
	}
}

void USGAttackAbility::HandleFireProjectile(FGameplayEventData Payload)
{
	const USGProjectileNotify* Shot = Cast<USGProjectileNotify>(Payload.OptionalObject);
	AActor* Shooter = GetAvatarActorFromActorInfo();
	const ASGCombatUnit* ShooterUnit = Cast<ASGCombatUnit>(Shooter);
	if (!Shot || bAttackFinished || !Target || !Shooter || (ShooterUnit && ShooterUnit->IsDead()))
	{
		return;
	}
	const ACharacter* ShooterCharacter = Cast<ACharacter>(Shooter);
	const FTransform Muzzle = Shot->GetMuzzleTransform(ShooterCharacter ? ShooterCharacter->GetMesh() : nullptr);
	FActorSpawnParameters Params;
	Params.Owner = Shooter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* ShotClass = Shot->ProjectileClass ? Shot->ProjectileClass.Get() : ASGProjectile::StaticClass();
	ASGProjectile* Projectile = Shooter->GetWorld()->SpawnActor<ASGProjectile>(ShotClass, Muzzle, Params);
	if (!Projectile)
	{
		ResolveHit(Shot->MakeHitSpec()); // couldn't spawn: the hit still happens, so the turn stays fair
		return;
	}
	Projectile->OnWindowOpen.BindUObject(this, &USGAttackAbility::HandleProjectileWindowOpen);
	Projectile->OnArrived.BindUObject(this, &USGAttackAbility::HandleProjectileArrived);
	ProjectilesInFlight.Add(Projectile);
	// Parry assist (player setting) opens the orb's window earlier.
	Projectile->Launch(Target, Shot->MakeHitSpec(), Shot->Speed, Shot->WindowSeconds * USGUserSettings::ParryWindowScale(Target));
}

void USGAttackAbility::HandleProjectileWindowOpen(ASGProjectile* Projectile)
{
	if (USGReactionComponent* Reactions = TargetReactions.Get())
	{
		Reactions->OpenWindow(Projectile->GetHit(), Projectile->GetWindowSeconds(), GetAvatarActorFromActorInfo());
	}
}

void USGAttackAbility::HandleProjectileArrived(ASGProjectile* Projectile)
{
	const FSGHitOutcome Outcome = ResolveHit(Projectile->GetHit());
	Projectile->OnWindowOpen.Unbind();
	Projectile->OnArrived.Unbind();
	// Still "in flight" until it is gone: a parried shot flies back and hits its shooter, and that hit
	// belongs to this attack (the turn must not move on before it lands).
	Projectile->OnFinished.BindUObject(this, &USGAttackAbility::HandleProjectileFinished);
	// Parried: the shot goes back to its shooter carrying a share of the damage it would have done here.
	const float Reflected = Outcome.bNegated && Outcome.ReflectDamageFraction > 0.0f
		? FMath::Max(1.0f, FMath::RoundToFloat(EstimateHitDamage(Projectile->GetHit()) * Outcome.ReflectDamageFraction))
		: 0.0f;
	Projectile->Resolve(Outcome.bNegated, GetAvatarActorFromActorInfo(), Reflected);
}

void USGAttackAbility::HandleProjectileFinished(ASGProjectile* Projectile)
{
	Projectile->OnFinished.Unbind();
	ProjectilesInFlight.Remove(Projectile);
	if (bMontageFinished && ProjectilesInFlight.Num() == 0)
	{
		FinishMontageAttack();
	}
}

void USGAttackAbility::HandleMontageFinished()
{
	if (bMontageFinished)
	{
		return;
	}
	bMontageFinished = true;
	// A shot fired near the end of the montage may still be flying: its hit belongs to this attack.
	if (ProjectilesInFlight.Num() == 0)
	{
		FinishMontageAttack();
	}
}

void USGAttackAbility::FinishMontageAttack()
{
	if (bAttackFinished)
	{
		return;
	}
	bAttackFinished = true;
	if (USGReactionComponent* Reactions = TargetReactions.Get())
	{
		Reactions->EndIncomingAttack();
	}
	TargetReactions.Reset();
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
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
	// Shots still flying when the ability is cut short: drop them (no hit), never leave them orphaned.
	for (const TWeakObjectPtr<ASGProjectile>& Projectile : ProjectilesInFlight)
	{
		if (Projectile.IsValid())
		{
			Projectile->OnWindowOpen.Unbind();
			Projectile->OnArrived.Unbind();
			Projectile->OnFinished.Unbind();
			Projectile->Destroy();
		}
	}
	ProjectilesInFlight.Reset();
	// Ended some other way mid-montage (cancelled): never leave the defender "under attack".
	if (USGReactionComponent* Reactions = TargetReactions.Get())
	{
		Reactions->EndIncomingAttack();
	}
	TargetReactions.Reset();
	Target = nullptr;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
