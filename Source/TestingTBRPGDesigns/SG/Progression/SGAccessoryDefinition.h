#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SG/Data/SGUnitStats.h"
#include "SGAccessoryDefinition.generated.h"

class UStaticMesh;

/**
 * Accessory slots (Bible: the hero AND the beast each have their own). Hero slots are the Bible's;
 * the beast's three are a builder assumption (QUESTIONS Q1) until the owner decides.
 */
UENUM(BlueprintType)
enum class ESGAccessorySlot : uint8
{
	HeroPiercing  UMETA(DisplayName = "Hero - Piercing"),
	HeroNecklace  UMETA(DisplayName = "Hero - Necklace"),
	HeroBracelet  UMETA(DisplayName = "Hero - Bracelet"),
	BeastHorn     UMETA(DisplayName = "Beast - Horn Ring"),
	BeastCollar   UMETA(DisplayName = "Beast - Collar"),
	BeastCharm    UMETA(DisplayName = "Beast - Spine Charm"),
};

/**
 * One accessory (M6): stat bonuses (applied as an infinite GameplayEffect on the hero's ASC, which the beast
 * shares) plus an optional mesh attached to a bone of the hero or the beast.
 *
 * Beast accessories change the SHARED stats too: hero and beast are one combat unit (Bible core rule).
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGAccessoryDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	ESGAccessorySlot Slot = ESGAccessorySlot::HeroNecklace;

	// Added to the wearer's stats while equipped (any field can be 0).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FSGUnitStats StatBonus;

	// Shown on the model. Empty = no visual.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMesh> Mesh;

	// Bone or socket on the hero's / beast's skeleton.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	FName AttachBone = TEXT("neck_01");

	// Offset, rotation and scale relative to the bone.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	FTransform AttachOffset;

	// Turns the Gear action takes in battle to put this on. 0 = the slot's default from the battle
	// settings (the beast's gear is quicker to swap than the hero's).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle", meta = (ClampMin = "0"))
	int32 BattleSwapTurns = 0;

	bool IsBeastSlot() const { return Slot >= ESGAccessorySlot::BeastHorn; }

	/** BattleSwapTurns, or the slot's default when 0. */
	int32 GetBattleSwapTurns() const;

	/** "Piercing", "Collar"... */
	static FText GetSlotLabel(ESGAccessorySlot InSlot);

	/** "+3 ATK  +20 HP" */
	FText DescribeBonus() const;
};
