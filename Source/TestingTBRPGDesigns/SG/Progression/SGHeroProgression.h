#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SGHeroProgression.generated.h"

class USGSkillDefinition;

/**
 * How the hero grows (M6): the XP needed for each level and the skills that come with them.
 * Stats per level come from the hero's own BaseStats + StatGrowthPerLevel (BP_SGHero); this asset
 * only decides WHEN a level is reached and WHAT it unlocks.
 *
 * Bible: heroes level up and levels unlock Beast Skills in three branches. Beasts do NOT evolve, so a
 * level never changes the beast itself, only what the hero can ask of it.
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGHeroProgression : public UDataAsset
{
	GENERATED_BODY()

public:
	// XP needed to go from level i+1 to level i+2 (index 0 = Lv1 -> Lv2). Its length + 1 is the level cap.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Levels")
	TArray<int32> XPToNextLevel;

	// Every skill the hero can learn; each unlocks at its own UnlockLevel.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skills")
	TArray<TObjectPtr<USGSkillDefinition>> Skills;

	int32 GetMaxLevel() const { return XPToNextLevel.Num() + 1; }

	/** XP needed to leave Level, or 0 at the cap. */
	int32 GetXPToNext(int32 Level) const
	{
		return XPToNextLevel.IsValidIndex(Level - 1) ? XPToNextLevel[Level - 1] : 0;
	}
};
