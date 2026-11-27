#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SGAccessoryPickup.generated.h"

class UNiagaraComponent;
class USGAccessoryDefinition;
class USphereComponent;
class UStaticMeshComponent;

/**
 * An accessory lying in the dungeon (M6): walk into it and the hero (or the beast, by slot) wears it
 * at once. The slice has no inventory screen, so finding = equipping; the toast says what it does.
 *
 * Place it in a level and set Accessory; the floating mesh and the glow come from the accessory itself.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGAccessoryPickup : public AActor
{
	GENERATED_BODY()

public:
	ASGAccessoryPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USGAccessoryDefinition> Accessory;

	// Spin speed of the floating mesh.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (Units = "deg"))
	float SpinDegreesPerSecond = 60.0f;

	// Size of the floating mesh (the accessory's own scale is for wearing, usually tiny).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	float DisplayScale = 0.6f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Display;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> Glow;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	float Age = 0.0f;
};
