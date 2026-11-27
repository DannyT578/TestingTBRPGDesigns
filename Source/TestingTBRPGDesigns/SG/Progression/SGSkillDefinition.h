#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SGSkillDefinition.generated.h"

class UAnimationAsset;
class UNiagaraSystem;
class USGAimRingConfig;

/** Where a skill lives in the battle menu (Bible: Beast Skills in three branches, plus Spirit Specials). */
UENUM(BlueprintType)
enum class ESGSkillCategory : uint8
{
	BeastSupport  UMETA(DisplayName = "Beast Skill - Support"),
	BeastDefend   UMETA(DisplayName = "Beast Skill - Defend"),
	BeastAttack   UMETA(DisplayName = "Beast Skill - Attack"),
	SpiritSpecial UMETA(DisplayName = "Spirit Special"),
};

UENUM(BlueprintType)
enum class ESGSkillTargeting : uint8
{
	SingleEnemy, // pick a target, then the aim ring
	AllEnemies,  // aim ring on the middle enemy, every living enemy is hit
	Self,        // the hero (and so the shared hero+beast unit)
};

UENUM(BlueprintType)
enum class ESGSkillEffect : uint8
{
	Damage, // DamageMultiplier x the normal attack formula
	Heal,   // HealFraction of MaxHealth
	Buff,   // BuffAmount added to BuffStat for BuffTurns of the owner's turns
};

UENUM(BlueprintType)
enum class ESGBuffStat : uint8
{
	Attack,
	Defense,
	Speed,
};

/**
 * One skill, as data (M6): a Beast Skill in one of the three branches, or a Spirit Special.
 *
 * Every skill runs through ONE ability class (USGSkillAbility): the hero grants it once per unlocked skill,
 * with this asset as the spec's SourceObject, so each skill is its own GAS ability spec (own cost check,
 * visible in showdebug) without a Blueprint per skill. A skill that needs behaviour this can't describe gets
 * its own ability class later; the menu and progression don't care which class runs it.
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGSkillDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	ESGSkillCategory Category = ESGSkillCategory::BeastAttack;

	// The hero level at which this skill is learned (USGHeroProgression lists the skills).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unlock", meta = (ClampMin = "1"))
	int32 UnlockLevel = 1;

	// Spirit spent on use (Bible: Spirit Specials and some Beast Skills cost Spirit). 0 = free.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cost", meta = (ClampMin = "0"))
	float SpiritCost = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	ESGSkillTargeting Targeting = ESGSkillTargeting::SingleEnemy;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	ESGSkillEffect Effect = ESGSkillEffect::Damage;

	// Damage: multiplies the normal attack damage (and stacks with the aim grade and crits).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Damage", meta = (ClampMin = "0", EditCondition = "Effect == ESGSkillEffect::Damage"))
	float DamageMultiplier = 1.0f;

	// Damage: this skill's aim ring (e.g. a 3-ring sequence for a Spirit Special). Empty = the hero's normal ring.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Damage", meta = (EditCondition = "Effect == ESGSkillEffect::Damage"))
	TObjectPtr<USGAimRingConfig> AimRing;

	// Heal: share of MaxHealth restored.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Heal", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "Effect == ESGSkillEffect::Heal"))
	float HealFraction = 0.3f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Buff", meta = (EditCondition = "Effect == ESGSkillEffect::Buff"))
	ESGBuffStat BuffStat = ESGBuffStat::Defense;

	// Buff: flat amount added to the stat.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Buff", meta = (EditCondition = "Effect == ESGSkillEffect::Buff"))
	float BuffAmount = 5.0f;

	// Buff: how many of the hero's own turns it lasts (counted at the end of each hero turn).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Buff", meta = (ClampMin = "1", EditCondition = "Effect == ESGSkillEffect::Buff"))
	int32 BuffTurns = 3;

	// Non-damage skills: the beast plays this (a roar). Damage skills use the beast's leap-and-strike.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UAnimationAsset> BeastAnimation;

	// Spawned at the moment the skill lands: on the hero (Self) or on each enemy hit.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	bool IsSpiritSpecial() const { return Category == ESGSkillCategory::SpiritSpecial; }

	/** "[Attack] Rending Pounce  (20 SR)" */
	FText GetMenuLabel() const;

	/** "Attack" / "Defend" / "Support" / "Spirit" */
	static FText GetCategoryLabel(ESGSkillCategory InCategory);
};
