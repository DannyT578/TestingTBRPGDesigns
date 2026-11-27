#pragma once

#include "CoreMinimal.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SGHeroCharacter.generated.h"

class ASGBeastActor;
class UAnimSequenceBase;
class UCameraComponent;
class UInputAction;
class USGAimRingConfig;
class USGReactionComponent;
struct FSGReactionNotice;
class USpringArmComponent;
struct FInputActionValue;

/**
 * The player's hero: third-person movement and camera during exploration.
 *
 * The hero only REACTS to input actions (move / look / jump). Which actions are active at a
 * given moment is decided by ASGPlayerController's mapping contexts. That split lets battle
 * mode simply stop feeding movement actions instead of the hero checking "am I in battle?".
 *
 * Mesh, animation Blueprint and every tunable value are set in BP_SGHero (Manny is the
 * placeholder model until a hero is designed).
 */
UCLASS(Abstract)
class TESTINGTBRPGDESIGNS_API ASGHeroCharacter : public ASGCombatUnit
{
	GENERATED_BODY()

public:
	ASGHeroCharacter();

	virtual FText GetUnitDisplayName() const override { return DisplayName; }

	/** Back to full starting stats and alive (battle retry, or after a win when the settings say so). */
	void ResetToStartingStats();

	/** The spirit beast bound to this hero (spawned hidden at BeginPlay; null if BeastClass is unset). */
	UFUNCTION(BlueprintPure, Category = "Beast")
	ASGBeastActor* GetBeast() const { return Beast; }

	/** Parry and other reactions to enemy attack windows (M5). */
	USGReactionComponent* GetReactions() const { return Reactions; }

	// The beast joins the hero's actions: these forward to it (hero + beast are one unit).
	virtual void BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds) override;
	virtual void PlayHitReaction() override;
	virtual void PlayDeath() override;
	virtual const USGAimRingConfig* GetAimRingConfig() const override;
	virtual void GetStrikingActors(TArray<AActor*>& OutActors) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FText DisplayName = NSLOCTEXT("SG", "HeroName", "Hero");

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// The hero's (and its beast's, since they share one unit) stats at level 1.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FSGUnitStats BaseStats;

	// Added per level above 1.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	FSGUnitStats StatGrowthPerLevel;

	// Starting level. M6's progression system will own this at runtime.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1"))
	int32 StartingLevel = 1;

	// This hero's permanent beast (Bible: one beast per hero, no swapping). BP_SGBeast_Rougarou for the slice.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast")
	TSubclassOf<ASGBeastActor> BeastClass;

	// Gesture the hero plays (in place) to send the beast in on Attack. Placeholder until a real
	// "command" animation exists; unset = no gesture.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast")
	TObjectPtr<UAnimSequenceBase> CommandBeastAnim;

	// Anim Blueprint slot the gesture plays in.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast")
	FName CommandBeastSlot = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beast", meta = (ClampMin = "0.1"))
	float CommandBeastPlayRate = 1.0f;

	// The aim ring the hero's Attack uses (Bible: every player attack has one). DA_SG_AimRing_Basic for
	// the slice. Unset = attacks land with no input (multiplier 1).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USGAimRingConfig> AimRing;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Answers enemy reaction windows (parry). Its handlers and Perfect Defense tuning are edited on BP_SGHero.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USGReactionComponent> Reactions;

	// Camera boom: pulls toward the hero when something blocks the view.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	// Gamepad right stick (and anything else that yields an absolute look rate).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	// Mouse delta. A separate action so mouse and stick can get different sensitivity.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// Multiplier on stick look input (X = yaw, Y = pitch).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Sensitivity")
	FVector2D StickLookSensitivity = FVector2D(1.0, 1.0);

	// Multiplier on mouse look input (X = yaw, Y = pitch).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Sensitivity")
	FVector2D MouseLookSensitivity = FVector2D(1.0, 1.0);

private:
	UPROPERTY(Transient)
	TObjectPtr<ASGBeastActor> Beast;

	void ApplyLook(const FVector2D& LookAxis, const FVector2D& Sensitivity);

	// The beast steps in front on a parry and goes back home after the attack (Bible: "the beast can
	// step in front to block"). Bound to the reaction component's notices.
	void HandleReactionNotice(const FSGReactionNotice& Notice);
	void HandleIncomingAttackEnded(AActor* Attacker);
	void MouseLook(const FInputActionValue& Value);
};
