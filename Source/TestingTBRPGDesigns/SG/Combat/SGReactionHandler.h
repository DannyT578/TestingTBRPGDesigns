#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "SGReactionHandler.generated.h"

class USGReactionComponent;

/** Hit feel without an aim grade: hitstop on the actors in the exchange plus a camera shake. */
USTRUCT(BlueprintType)
struct FSGHitFeel
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feel", meta = (ClampMin = "0", Units = "s"))
	float HitstopSeconds = 0.0f;

	// Degrees of camera wobble at the peak. 0 = no shake.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feel", meta = (ClampMin = "0"))
	float ShakeAmplitude = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feel", meta = (ClampMin = "0", Units = "s"))
	float ShakeSeconds = 0.2f;
};

/**
 * Identifies one incoming hit and how it can be answered. Comes from a reaction-window notify on a montage,
 * or from a projectile in flight (the window opens as it nears the target and closes when it arrives).
 */
USTRUCT()
struct FSGHitSpec
{
	GENERATED_BODY()

	FGameplayTag ReactionType;
	int32 HitId = 1;
	float DamageScale = 1.0f;
};

/** One open reaction window on the defender, from its notify opening to its closing. */
USTRUCT()
struct FSGReactionWindow
{
	GENERATED_BODY()

	FGameplayTag Type;
	int32 HitId = 0;
	float DamageScale = 1.0f;
	float Duration = 0.0f;
	double OpenedAt = 0.0;          // world time
	TWeakObjectPtr<AActor> Attacker;
	bool bReacted = false;          // the matching input came while it was open
};

/** What happens to a hit when its window closes. Handlers edit it; the attack ability applies it. */
USTRUCT()
struct FSGHitOutcome
{
	GENERATED_BODY()

	// True = no damage, no flinch (a parry).
	bool bNegated = false;
	// Multiplies the hit's damage when it isn't negated (a future "guard" could use 0.5).
	float DamageMultiplier = 1.0f;
	// The hit was answered by a reaction that counts toward Perfect Defense.
	bool bDefended = false;
	// For projectiles: share of the shot's damage it deals to its SHOOTER when sent back (0 = none).
	float ReflectDamageFraction = 0.0f;
};

UENUM(BlueprintType)
enum class ESGReactionResult : uint8
{
	Success,         // reacted in time (PARRY!)
	Mistimed,        // pressed with no window open: locked out for a moment
	PerfectDefense,  // every hit of the attack defended
};

/** Something the player should see about a reaction (the battle flow shows it as a message and pop-up). */
USTRUCT(BlueprintType)
struct FSGReactionNotice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reaction") FGameplayTag Type;
	UPROPERTY(BlueprintReadOnly, Category = "Reaction") ESGReactionResult Result = ESGReactionResult::Success;
	UPROPERTY(BlueprintReadOnly, Category = "Reaction") FText Label;
	UPROPERTY(BlueprintReadOnly, Category = "Reaction") FLinearColor Color = FLinearColor::White;
	UPROPERTY(BlueprintReadOnly, Category = "Reaction") float SpiritGained = 0.0f;
	TWeakObjectPtr<AActor> Attacker; // C++ only (who swung)
};

/**
 * How ONE kind of reaction works (parry today; dodge, jump, counter or a QTE later).
 *
 * The extension point the Bible asks for: a new reaction type = a new Reaction.* tag + a subclass of this,
 * added to the defender's USGReactionComponent. The component, the notify and the attack ability don't
 * change, and existing handlers aren't touched: each handler only ever sees windows of its own tag.
 *
 * Lifetime of a window, as the handler sees it:
 *   input while a window of my type is open  -> TryReact()       (true = this window counts as reacted)
 *   input with no window of my type open     -> OnMistimed()     (e.g. a short lockout against mashing)
 *   window closes                            -> ResolveHit()     (decide damage, grant rewards, play feel)
 *
 * EditInlineNew + DefaultToInstanced: handlers are created INSIDE the component (each hero gets its own
 * copy with its own tuning), and are edited inline in BP_SGHero's details panel, not as separate assets.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class TESTINGTBRPGDESIGNS_API USGReactionHandler : public UObject
{
	GENERATED_BODY()

public:
	const FGameplayTag& GetReactionType() const { return ReactionType; }

	/** False while this reaction's input is ignored (e.g. lockout after a mistimed press). */
	virtual bool IsInputAccepted(const USGReactionComponent& Owner) const { return true; }

	/** The input came while Window (of this handler's type, not yet reacted) is open. True = reacted. */
	virtual bool TryReact(USGReactionComponent& Owner, FSGReactionWindow& Window) { return true; }

	/** The input came with no window of this type open. */
	virtual void OnMistimed(USGReactionComponent& Owner) {}

	/** Window closed: the hit lands now. Edit Outcome (negate, scale) and play rewards/feel. */
	virtual void ResolveHit(USGReactionComponent& Owner, const FSGReactionWindow& Window, FSGHitOutcome& Outcome) {}

	/** A new incoming attack starts (reset per-attack state). */
	virtual void ResetForAttack() {}

protected:
	// The window type this handler answers. Set by each subclass; editable so one class can serve variants.
	UPROPERTY(EditDefaultsOnly, Category = "Reaction", meta = (Categories = "Reaction"))
	FGameplayTag ReactionType;

	// Does a successful reaction count toward Perfect Defense ("defended every hit")?
	UPROPERTY(EditDefaultsOnly, Category = "Reaction")
	bool bCountsForPerfectDefense = true;

	bool CountsForPerfectDefense() const { return bCountsForPerfectDefense; }
};

/**
 * Parry (Bible, E33 style): press Parry while the window is open and the hit is negated.
 * Each parry grants Spirit and plays a sharp hit feel; pressing with no window open locks the button
 * out for MissLockoutSeconds, so mashing doesn't work.
 */
UCLASS(meta = (DisplayName = "Parry"))
class TESTINGTBRPGDESIGNS_API USGParryHandler : public USGReactionHandler
{
	GENERATED_BODY()

public:
	USGParryHandler();

	virtual bool IsInputAccepted(const USGReactionComponent& Owner) const override;
	virtual void OnMistimed(USGReactionComponent& Owner) override;
	virtual void ResolveHit(USGReactionComponent& Owner, const FSGReactionWindow& Window, FSGHitOutcome& Outcome) override;
	virtual void ResetForAttack() override { LockedUntil = 0.0; }

protected:
	// Spirit added per successful parry (Bible: the Spirit meter fills with each parry).
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0"))
	float SpiritPerParry = 10.0f;

	// A parried PROJECTILE flies back and hits its shooter for this share of the damage it would have
	// done to the hero (owner: "very small amounts, like 60%"). 0 = deflected shots are harmless.
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0", ClampMax = "2"))
	float ReflectedShotDamage = 0.6f;

	// After a press with no window open, Parry is ignored for this long. 0 = mashing allowed.
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0", Units = "s"))
	float MissLockoutSeconds = 0.35f;

	// Hitstop + shake when a blow is deflected (sharper than a normal hit, so a parry FEELS different).
	UPROPERTY(EditDefaultsOnly, Category = "Parry")
	FSGHitFeel ParryFeel;

	UPROPERTY(EditDefaultsOnly, Category = "Parry|UI")
	FText Label;

	UPROPERTY(EditDefaultsOnly, Category = "Parry|UI")
	FLinearColor Color = FLinearColor(0.35f, 0.85f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Parry|UI")
	FText MistimedLabel;

private:
	double LockedUntil = 0.0;
};
