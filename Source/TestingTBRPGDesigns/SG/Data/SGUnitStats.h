#pragma once

#include "CoreMinimal.h"
#include "SGUnitStats.generated.h"

/**
 * Authoring format for a unit's starting stats: values at level 1 plus how much each grows per level.
 * Used by the hero (BP_SGHero) and by every enemy definition (DA_Enemy_*); a formation slot's
 * Level picks the point on that line.
 *
 * Linear growth keeps the slice simple and readable. If balancing needs curves later, swap this
 * for Curve Table rows without touching the attribute set (see learning/Data_Assets_vs_DataTables).
 */
USTRUCT(BlueprintType)
struct FSGUnitStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float MaxHealth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Attack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Defense = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Speed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Luck = 0.0f;

	// Size of the Spirit Reserve. Enemies usually have 0 (they don't use Spirit).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float MaxSpirit = 0.0f;

	/** Stats at Level, given these as level-1 values and Growth as the per-level increase. */
	FSGUnitStats AtLevel(const FSGUnitStats& Growth, int32 Level) const
	{
		const float Steps = static_cast<float>(FMath::Max(Level, 1) - 1);
		FSGUnitStats Out;
		Out.MaxHealth = MaxHealth + Growth.MaxHealth * Steps;
		Out.Attack    = Attack    + Growth.Attack    * Steps;
		Out.Defense   = Defense   + Growth.Defense   * Steps;
		Out.Speed     = Speed     + Growth.Speed     * Steps;
		Out.Luck      = Luck      + Growth.Luck      * Steps;
		Out.MaxSpirit = MaxSpirit + Growth.MaxSpirit * Steps;
		return Out;
	}
};
