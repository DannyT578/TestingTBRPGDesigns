#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SGEncounter.generated.h"

class UCapsuleComponent;
class USGBattleFormation;
class USGEnemyDefinition;
class USGAccessoryDefinition;
class USkeletalMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSGEncounterEvent, class ASGEncounter*, Encounter);

/**
 * A visible enemy in the dungeon. Touching it starts a battle against its Formation.
 *
 * Appearance and formation are two independent fields on purpose: what you SEE (FreeRoamAppearance)
 * says nothing about what you FIGHT (Formation), so one model can hide different battles.
 * The encounter does not run the battle; it hands itself to USGBattleSubsystem.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGEncounter : public AActor
{
	GENERATED_BODY()

public:
	ASGEncounter();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintPure, Category = "Encounter")
	USGBattleFormation* GetFormation() const { return Formation; }

	UFUNCTION(BlueprintPure, Category = "Encounter")
	bool IsDefeated() const { return bDefeated; }

	/** Winning this encounter ends the slice (end screen, M8). */
	bool IsFinalEncounter() const { return bFinalEncounter; }

	/** Called by the battle flow after a win: hides the enemy and stops it triggering again. */
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void MarkDefeated();

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FSGEncounterEvent OnDefeated;

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	// The touch volume. Larger than the body so contact registers before the hero bumps into it.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	TObjectPtr<UCapsuleComponent> TouchTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	// What the player sees walking around. Applied in the editor too (OnConstruction).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TObjectPtr<USGEnemyDefinition> FreeRoamAppearance;

	// Who the player fights when touching this enemy.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TObjectPtr<USGBattleFormation> Formation;
	// (Where the battle happens is decided by the formation's Stage - decision 0005.)

	// The slice's last fight (the boss): winning it shows the end screen.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	bool bFinalEncounter = false;

	// Accessories won with this fight (worn at once if the slot is free, otherwise into the bag).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TArray<TObjectPtr<USGAccessoryDefinition>> Rewards;

public:
	TArray<const USGAccessoryDefinition*> GetRewards() const
	{
		TArray<const USGAccessoryDefinition*> Out;
		for (const USGAccessoryDefinition* Reward : Rewards)
		{
			Out.Add(Reward);
		}
		return Out;
	}

protected:

private:
	// Runtime state only. Respawn rules (QUESTIONS Q5) will reset this later.
	bool bDefeated = false;
};
