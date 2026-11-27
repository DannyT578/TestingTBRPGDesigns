#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SGBattleTransition.generated.h"

class APlayerController;

/**
 * The visual bridge between exploration and a battle stage (and back).
 *
 * The battle flow calls Cover() (screen goes from the world to fully hidden), waits CoverSeconds,
 * swaps worlds behind the cover (streams the stage, moves the hero), then calls Reveal().
 * The flow owns the TIMING; a transition only owns the LOOK, so new looks need no flow changes.
 *
 * The C++ default is a camera fade. Blueprint subclasses override Cover/Reveal for richer effects
 * (BP_SGTransition_Shatter: an E33-style screen shatter). Chosen in Project Settings.
 */
UCLASS(Blueprintable)
class TESTINGTBRPGDESIGNS_API USGBattleTransition : public UObject
{
	GENERATED_BODY()

public:
	/** Hides the screen over Seconds. Must be fully covered by the end (the world swaps right after). */
	UFUNCTION(BlueprintNativeEvent, Category = "Transition")
	void Cover(APlayerController* Player, float Seconds);

	/** Shows the (new) world again over Seconds. */
	UFUNCTION(BlueprintNativeEvent, Category = "Transition")
	void Reveal(APlayerController* Player, float Seconds);

	// GetWorld() lets Blueprint subclasses use timers, Delay nodes and spawning.
	virtual UWorld* GetWorld() const override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition")
	FLinearColor FadeColor = FLinearColor::Black;
};
