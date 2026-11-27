#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "SGStatEffects.generated.h"

/**
 * Small C++ GameplayEffects used by skills and accessories (M6). Each is a fixed shape (which attribute,
 * which operation) whose AMOUNT comes from the caller (SetByCaller), so the numbers live in data assets
 * (skill / accessory definitions) and one effect class serves every skill of its kind.
 */

/** Instant: Health += SetByCaller(Data.Heal). The AttributeSet clamps it to MaxHealth. */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGHealEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	USGHealEffect();
};

/**
 * Infinite: Stat += SetByCaller(Data.BuffMagnitude). Infinite because GE durations are in SECONDS and
 * buffs here last a number of TURNS: the battle flow removes the effect when its turns run out.
 */
UCLASS(Abstract)
class TESTINGTBRPGDESIGNS_API USGStatBuffEffect : public UGameplayEffect
{
	GENERATED_BODY()
protected:
	void Init(const struct FGameplayAttribute& Attribute);
};

UCLASS() class TESTINGTBRPGDESIGNS_API USGBuffAttackEffect : public USGStatBuffEffect { GENERATED_BODY() public: USGBuffAttackEffect(); };
UCLASS() class TESTINGTBRPGDESIGNS_API USGBuffDefenseEffect : public USGStatBuffEffect { GENERATED_BODY() public: USGBuffDefenseEffect(); };
UCLASS() class TESTINGTBRPGDESIGNS_API USGBuffSpeedEffect : public USGStatBuffEffect { GENERATED_BODY() public: USGBuffSpeedEffect(); };

/**
 * Infinite: an equipped accessory. Adds SetByCaller(Data.Stat.*) to each of the six stats (0 when the
 * accessory doesn't touch it). Removed when the accessory is unequipped.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGAccessoryEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	USGAccessoryEffect();
};
