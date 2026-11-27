#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SGAimRing.generated.h"

/**
 * One run of the aim ring: the rules, with no UI and no input code.
 *
 *   WaitingForPress --Press()--> Closing --Release() or too late--> graded
 *     -> next ring (WaitingForPress, after StepGapSeconds) ... -> Finished
 *
 * Why a plain UObject: grading is pure timing logic. Keeping it apart from widgets and input means
 * the battle flow drives it (Press/Release/Tick), the HUD only reads it (GetOuterScale...), and the
 * debug auto-battle can play it with exactly the same rules as a human.
 *
 * Time is measured from the press, and the grade comes from how far the release is from the moment
 * the rings align (CloseSeconds). Early and late are treated the same.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGAimRing : public UObject
{
	GENERATED_BODY()

public:
	enum class EPhase : uint8 { WaitingForPress, Closing, BetweenRings, Finished };

	void Start(const USGAimRingConfig* InConfig);

	/** Starts the current ring closing. Returns false if the ring wasn't waiting for a press. */
	bool Press();

	/** Grades the current ring if it is closing. */
	void Release();

	/** Advances time; misses the ring automatically once it is too late to release. */
	void Tick(float DeltaSeconds);

	EPhase GetPhase() const { return Phase; }
	bool IsFinished() const { return Phase == EPhase::Finished; }
	const USGAimRingConfig* GetConfig() const { return Config; }
	int32 GetStepIndex() const { return StepIndex; }
	int32 GetNumSteps() const;

	/** Outer ring radius as a multiple of the inner ring's (1 = aligned). */
	float GetOuterScale() const;

	/** The +/- scale bands around 1 that count as Perfect and Good for the current ring (for drawing). */
	void GetBands(float& OutPerfect, float& OutGood) const;

	/** Most recent grade, and seconds since it was scored (for the pop-up). Valid once a ring has been graded. */
	bool HasLastGrade() const { return Grades.Num() > 0; }
	ESGAimGrade GetLastGrade() const { return Grades.Num() > 0 ? Grades.Last() : ESGAimGrade::Miss; }
	float GetSecondsSinceGrade() const { return SinceGrade; }

	/** The attack's overall grade: the WORST ring (a combo is only Perfect if every ring was). */
	ESGAimGrade GetFinalGrade() const;

	/** The attack's damage multiplier: the average of each ring's multiplier. */
	float GetFinalMultiplier() const;

	/** Pure grading rule: a release HeldSeconds after the press, on Step. */
	static ESGAimGrade GradeRelease(const FSGAimRingStep& Step, float HeldSeconds);

private:
	const FSGAimRingStep* CurrentStep() const;
	void Grade(ESGAimGrade Grade);

	UPROPERTY() TObjectPtr<const USGAimRingConfig> Config;

	EPhase Phase = EPhase::Finished;
	int32 StepIndex = 0;
	float Elapsed = 0.0f;    // since the press (Closing) or since the grade (BetweenRings)
	float SinceGrade = 0.0f;
	TArray<ESGAimGrade> Grades;
};
