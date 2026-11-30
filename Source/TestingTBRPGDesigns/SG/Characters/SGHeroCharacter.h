#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "ActiveGameplayEffectHandle.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Progression/SGAccessoryDefinition.h"
#include "SGHeroCharacter.generated.h"

class ASGBeastActor;
class UAnimSequenceBase;
class UCameraComponent;
class UInputAction;
class USGAimRingConfig;
class USGReactionComponent;
class USGHeroProgression;
class USGSkillDefinition;
class UStaticMeshComponent;
struct FSGReactionNotice;
class USpringArmComponent;
struct FInputActionValue;

/** What a batch of XP did (M6): shown on the victory screen. */
struct FSGLevelUpReport
{
	int32 OldLevel = 1;
	int32 NewLevel = 1;
	TArray<const USGSkillDefinition*> NewSkills;
	bool LeveledUp() const { return NewLevel > OldLevel; }
};

/** One equipped accessory: its definition, the stat effect it applied, and the mesh shown for it. */
USTRUCT()
struct FSGEquippedAccessory
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<USGAccessoryDefinition> Definition;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MeshComponent;
	FActiveGameplayEffectHandle Effect;
};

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

	/** Back to full stats at the CURRENT level and alive (battle retry, or after a win when the settings say so). */
	void ResetToStartingStats();

	// ---- Progression (M6) ----

	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetHeroLevel() const { return HeroLevel; }

	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetXP() const { return XP; }

	/** XP needed to reach the next level (0 at the level cap). */
	int32 GetXPToNext() const;

	/** Adds XP, levels up as often as it reaches (stats grow, new skills are granted). */
	FSGLevelUpReport AddXP(int32 Amount);

	/** Learned skills of one kind, in progression order. bActiveOnly: only the ones set to show in battle. */
	TArray<const USGSkillDefinition*> GetLearnedSkills(bool bSpiritSpecials, bool bActiveOnly = false) const;

	// ---- Skill loadout (Tab menu) ----
	// Beast Skills are limited to MaxActiveBeastSkills in the battle menu; the player picks which.

	bool IsSkillActive(const USGSkillDefinition* Skill) const;
	/** Shows/hides a learned skill in the battle menu. False if that would break the Beast Skill limit. */
	bool SetSkillActive(const USGSkillDefinition* Skill, bool bActive);
	int32 GetMaxActiveBeastSkills() const { return MaxActiveBeastSkills; }
	const USGHeroProgression* GetProgression() const { return Progression; }

	/** The granted ability spec that runs Skill (invalid if not learned). */
	FGameplayAbilitySpecHandle GetSkillSpec(const USGSkillDefinition* Skill) const;

	// ---- Accessories (M6) ----

	/** Puts Accessory in its slot (replacing what was there): applies its stats and shows its mesh. */
	void Equip(const USGAccessoryDefinition* Accessory);

	const USGAccessoryDefinition* GetEquipped(ESGAccessorySlot Slot) const;

	/** Takes off whatever is in Slot (it stays in the inventory). */
	void Unequip(ESGAccessorySlot Slot);

	bool IsEquipped(const USGAccessoryDefinition* Accessory) const;

	/** Adds Accessory to the inventory (once). bEquipIfFree: also wear it if its slot is empty. Returns true if worn. */
	bool AddAccessory(const USGAccessoryDefinition* Accessory, bool bEquipIfFree);

	/** Every accessory the hero owns, worn or not, in the order they were found. */
	TArray<const USGAccessoryDefinition*> GetOwnedAccessories() const;

	/** The spirit beast bound to this hero (spawned hidden at BeginPlay; null if BeastClass is unset). */
	UFUNCTION(BlueprintPure, Category = "Beast")
	ASGBeastActor* GetBeast() const { return Beast; }

	/** Parry and other reactions to enemy attack windows (M5). */
	USGReactionComponent* GetReactions() const { return Reactions; }

	// The beast joins the hero's actions: these forward to it (hero + beast are one unit).
	virtual void BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds) override;
	/** A support/defend skill: the hero gestures, the beast plays BeastAnimation. Outputs like the attack. */
	void BeginSupportPresentation(UAnimationAsset* BeastAnimation, float& OutImpactSeconds, float& OutTotalSeconds);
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

	// Level the hero starts the game at. At runtime the level grows with XP (M6).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1"))
	int32 StartingLevel = 1;

	// XP per level and the skills each level unlocks (DA_SG_HeroProgression).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression")
	TObjectPtr<USGHeroProgression> Progression;

	// Worn from the start (hero AND beast slots).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression")
	TArray<TObjectPtr<USGAccessoryDefinition>> StartingAccessories;

	// Owned from the start but not worn (in the bag: equip them from the Tab menu or the battle Gear action).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression")
	TArray<TObjectPtr<USGAccessoryDefinition>> StartingInventory;

	// How many Beast Skills the battle menu holds at once. Learning more means choosing (Tab menu > Skills).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression", meta = (ClampMin = "1"))
	int32 MaxActiveBeastSkills = 4;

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

	/** Grants an ability spec for every skill unlocked at or below HeroLevel that isn't granted yet. */
	TArray<const USGSkillDefinition*> GrantUnlockedSkills();

	int32 HeroLevel = 1;
	int32 XP = 0; // progress inside the current level

	// Not a UPROPERTY: the skill assets are kept alive by Progression, which lists them.
	TMap<const USGSkillDefinition*, FGameplayAbilitySpecHandle> SkillSpecs;
	UPROPERTY(Transient) TMap<ESGAccessorySlot, FSGEquippedAccessory> Equipped;
	UPROPERTY(Transient) TArray<TObjectPtr<USGAccessoryDefinition>> OwnedAccessories;
	// Learned skills the player took out of the battle menu.
	TSet<const USGSkillDefinition*> InactiveSkills;

	void ApplyLook(const FVector2D& LookAxis, const FVector2D& Sensitivity, bool bMouse);

	// The beast steps in front on a parry and goes back home after the attack (Bible: "the beast can
	// step in front to block"). Bound to the reaction component's notices.
	void HandleReactionNotice(const FSGReactionNotice& Notice);
	void HandleIncomingAttackEnded(AActor* Attacker);
	void MouseLook(const FInputActionValue& Value);
};
