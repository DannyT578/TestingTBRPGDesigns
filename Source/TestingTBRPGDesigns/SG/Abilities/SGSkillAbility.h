#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "SGSkillAbility.generated.h"

class USGSkillDefinition;

/**
 * Runs ONE skill (M6): a Beast Skill or a Spirit Special, described by the USGSkillDefinition that is this
 * ability spec's SourceObject. The hero grants one spec per unlocked skill (ASGHeroCharacter), and the battle
 * flow runs a specific spec with TriggerAbilityFromGameplayEvent(Event.Action.Skill), whose payload carries
 * the targets (TargetData) and the aim-ring result (EventMagnitude / InstigatorTags), like Attack.
 *
 * Cost: CheckCost/ApplyCost are overridden to read the skill's SpiritCost, so GAS itself refuses an
 * unaffordable skill and spends the Spirit on commit (through USGSpiritGainEffect with a negative amount).
 * The usual GAS route is a Cost GameplayEffect class per skill; overriding keeps the cost a number in the
 * skill's data asset instead of one GE asset per price.
 *
 *   Damage: the beast leaps at the (middle) target; at impact every target takes DamageMultiplier x attack.
 *   Heal / Buff: the beast roars (BeastAnimation); at impact the hero heals or gains a turn-limited buff.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGSkillAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	USGSkillAbility();

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** The skill a spec runs (its SourceObject). */
	static const USGSkillDefinition* GetSkill(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo);

private:
	UFUNCTION() void HandleImpact();
	UFUNCTION() void HandleRecovered();

	void ApplyDamage();
	void ApplyHeal();
	void ApplyBuff();
	/** bAura: attached to At with no time limit (the battle stops it when the buff ends). */
	class UNiagaraComponent* SpawnImpactEffect(const AActor* At, bool bAura = false) const;

	UPROPERTY() TObjectPtr<const USGSkillDefinition> Skill;
	UPROPERTY() TArray<TObjectPtr<AActor>> Targets;
	float AimMultiplier = 1.0f;
	FGameplayTag AimGrade;
	float RecoverSeconds = 0.0f;
};
