#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SGAimRingConfig.generated.h"

/** How well the player timed an aim ring. Ordered worst to best so grades can be compared with < and >. */
UENUM(BlueprintType)
enum class ESGAimGrade : uint8
{
	Miss,
	Good,
	Perfect,
};

/** One ring of an attack: an outer ring closes on the inner ring while the button is held. */
USTRUCT(BlueprintType)
struct FSGAimRingStep
{
	GENERATED_BODY()

	// Time for the outer ring to close from its start size onto the inner ring. Lower = harder/faster.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Ring", meta = (ClampMin = "0.1", Units = "s"))
	float CloseSeconds = 0.9f;

	// Outer ring's starting radius as a multiple of the inner ring's (3 = starts three times as big).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Ring", meta = (ClampMin = "1.1"))
	float StartScale = 3.0f;

	// Releasing within this many seconds of perfect alignment (early or late) is a Perfect.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Ring", meta = (ClampMin = "0", Units = "s"))
	float PerfectWindowSeconds = 0.07f;

	// Releasing within this many seconds is a Good. Outside it is a Miss; holding past it misses automatically.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Ring", meta = (ClampMin = "0", Units = "s"))
	float GoodWindowSeconds = 0.2f;
};

/** What a grade does to the hit. */
USTRUCT(BlueprintType)
struct FSGAimGradeTuning
{
	GENERATED_BODY()

	// Multiplies the attack's damage (stacks with a critical hit).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.0f;

	// Hitstop: attacker and victim freeze this long at the moment of impact. 0 = none.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade|Feel", meta = (ClampMin = "0", Units = "s"))
	float HitstopSeconds = 0.0f;

	// Camera shake at impact, in degrees of rotation at its peak. 0 = none.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade|Feel", meta = (ClampMin = "0"))
	float ShakeAmplitude = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade|Feel", meta = (ClampMin = "0", Units = "s"))
	float ShakeSeconds = 0.25f;

	// Shown over the ring when this grade is scored.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade|UI")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade|UI")
	FLinearColor Color = FLinearColor::White;
};

/**
 * Everything about the aim ring that a designer tunes: ring speeds, timing windows, and what each
 * grade does (damage, hitstop, shake, label). The hero points at one of these (BP_SGHero.AimRing).
 *
 * Why a Data Asset (not Project Settings): different attacks will want different rings (a heavy
 * Spirit Special with a slow ring sequence, a quick jab with one fast ring). A data asset per ring
 * setup lets each ability point at its own later, without code changes.
 */
UCLASS(BlueprintType)
class TESTINGTBRPGDESIGNS_API USGAimRingConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	USGAimRingConfig();

	// The rings of one attack, in order. The slice uses one; combos can list several.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings")
	TArray<FSGAimRingStep> Rings;

	// Inner ring radius on screen (Slate units at 1080p).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings|UI", meta = (ClampMin = "10"))
	float InnerRadius = 70.0f;

	// Pause between rings of a sequence, so the player can see each grade.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings", meta = (ClampMin = "0", Units = "s"))
	float StepGapSeconds = 0.2f;

	// How long the final grade stays on screen before the attack plays out.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings", meta = (ClampMin = "0", Units = "s"))
	float ResultHoldSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FSGAimGradeTuning Perfect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FSGAimGradeTuning Good;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FSGAimGradeTuning Miss;

	const FSGAimGradeTuning& GetTuning(ESGAimGrade Grade) const;
};
