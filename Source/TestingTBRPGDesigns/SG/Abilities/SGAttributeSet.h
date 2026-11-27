#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "SGAttributeSet.generated.h"

/**
 * Every stat a combat unit has. One instance per combat unit; the hero's is shared with its beast
 * (the beast has no stats of its own - Bible core rule).
 *
 * Each attribute is an FGameplayAttributeData = BASE value (permanent, changed by instant effects
 * such as damage) + CURRENT value (base + active temporary modifiers such as a 3-turn buff).
 *
 * "Spirit" is the owner's Spirit Reserve (SR). Luck feeds crits (M2 task 4) and rare-item steal
 * chance (planned); Speed feeds turn order and steal success (owner answer A8).
 *
 * Never set these directly in gameplay code: change them through GameplayEffects so buffs, costs
 * and debug tools all see the change. The only exception is initialization (ASGCombatUnit).
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	FGameplayAttributeData Attack;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Attack)

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	FGameplayAttributeData Defense;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Defense)

	// Initiative: higher acts earlier in the turn queue. Also steal success (planned).
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	FGameplayAttributeData Speed;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Speed)

	// Crit chance (M2 task 4) and rare-item steal chance (planned).
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	FGameplayAttributeData Luck;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Luck)

	// Spirit Reserve (SR): filled by parries (M5), spent by Spirit Specials / some Beast Skills (M6).
	UPROPERTY(BlueprintReadOnly, Category = "Spirit")
	FGameplayAttributeData Spirit;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, Spirit)

	UPROPERTY(BlueprintReadOnly, Category = "Spirit")
	FGameplayAttributeData MaxSpirit;
	ATTRIBUTE_ACCESSORS_BASIC(USGAttributeSet, MaxSpirit)

protected:
	// Clamps CURRENT values (what buffs/debuffs produce) before they are applied.
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	// Runs after an instant GameplayEffect changed a BASE value (damage, healing, Spirit gain):
	// the place to clamp the result so HP can't go below 0 or above max.
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
};
