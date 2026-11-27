#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SGBattleFormation.generated.h"

class USGEnemyDefinition;

/** One enemy in a formation: what it is, how strong this copy is, and where it stands. */
USTRUCT(BlueprintType)
struct FSGFormationSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Formation")
	TObjectPtr<USGEnemyDefinition> Enemy = nullptr;

	// Scales this copy's stats (M2). The same enemy type can appear at different levels.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Formation", meta = (ClampMin = "1"))
	int32 Level = 1;

	// Index into the arena's enemy positions (the arena defines the positions in M2).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Formation", meta = (ClampMin = "0"))
	int32 ArenaSlot = 0;
};

/**
 * WHO you fight when a battle starts, authored as a DA_Formation_* asset.
 *
 * Deliberately separate from the free-roam enemy you touch (ASGEncounter): the encounter only
 * points at a formation, so the same visible enemy can lead to entirely different battles
 * (owner's design, 2026-11-25), and one formation can be reused by many encounters.
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGBattleFormation : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Bible scope: up to 8 regular enemies plus a boss per battle. A design limit, not a tuning value.
	static constexpr int32 MaxRegularEnemies = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Formation")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Formation")
	TArray<FSGFormationSlot> Enemies;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Formation|Boss")
	bool bHasBoss = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Formation|Boss", meta = (EditCondition = "bHasBoss"))
	FSGFormationSlot Boss;

	// Which battle stage level this fight happens in. Empty = the project default
	// (Project Settings: DefaultStage, or DefaultBossStage when bHasBoss).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Formation|Stage")
	TSoftObjectPtr<UWorld> Stage;

	/** Human-readable summary, e.g. "Ambush: Melee Minion Lv2, Ranged Minion Lv2". For logs/debug UI. */
	UFUNCTION(BlueprintPure, Category = "Formation")
	FString Describe() const;

#if WITH_EDITOR
	// Catches authoring mistakes when the asset is saved or validated, instead of in a battle.
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
