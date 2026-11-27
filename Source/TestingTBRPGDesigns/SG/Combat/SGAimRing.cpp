#include "SG/Combat/SGAimRing.h"

#include "SG/Core/SGLog.h"

void USGAimRing::Start(const USGAimRingConfig* InConfig)
{
	Config = InConfig;
	Grades.Reset();
	StepIndex = 0;
	Elapsed = 0.0f;
	SinceGrade = 0.0f;
	// A config with no rings would leave the attack waiting forever: finish at once with no grades
	// (multiplier 1, a plain hit) and say so.
	if (!Config || Config->Rings.Num() == 0)
	{
		UE_LOG(LogSG, Warning, TEXT("Aim ring started without rings (config %s); skipping it."), *GetNameSafe(Config));
		Phase = EPhase::Finished;
		return;
	}
	Phase = EPhase::WaitingForPress;
}

int32 USGAimRing::GetNumSteps() const
{
	return Config ? Config->Rings.Num() : 0;
}

const FSGAimRingStep* USGAimRing::CurrentStep() const
{
	return Config && Config->Rings.IsValidIndex(StepIndex) ? &Config->Rings[StepIndex] : nullptr;
}

bool USGAimRing::Press()
{
	if (Phase != EPhase::WaitingForPress)
	{
		return false;
	}
	Phase = EPhase::Closing;
	Elapsed = 0.0f;
	return true;
}

void USGAimRing::Release()
{
	const FSGAimRingStep* Step = CurrentStep();
	if (Phase == EPhase::Closing && Step)
	{
		Grade(GradeRelease(*Step, Elapsed));
	}
}

void USGAimRing::Tick(float DeltaSeconds)
{
	SinceGrade += DeltaSeconds;
	const FSGAimRingStep* Step = CurrentStep();

	if (Phase == EPhase::Closing && Step)
	{
		Elapsed += DeltaSeconds;
		// Past the Good window there's no way to score anything but a Miss: end the ring now instead
		// of letting the outer ring shrink to nothing while the player holds.
		if (Elapsed > Step->CloseSeconds + Step->GoodWindowSeconds)
		{
			Grade(ESGAimGrade::Miss);
		}
	}
	else if (Phase == EPhase::BetweenRings)
	{
		Elapsed += DeltaSeconds;
		if (Elapsed >= Config->StepGapSeconds)
		{
			Phase = EPhase::WaitingForPress;
			Elapsed = 0.0f;
		}
	}
}

void USGAimRing::Grade(ESGAimGrade InGrade)
{
	Grades.Add(InGrade);
	SinceGrade = 0.0f;
	UE_LOG(LogSG, Log, TEXT("Aim ring %d/%d: %s (released at %.3fs)"), StepIndex + 1, GetNumSteps(),
		*UEnum::GetValueAsString(InGrade), Elapsed);

	++StepIndex;
	Elapsed = 0.0f;
	Phase = StepIndex < GetNumSteps() ? EPhase::BetweenRings : EPhase::Finished;
}

ESGAimGrade USGAimRing::GradeRelease(const FSGAimRingStep& Step, float HeldSeconds)
{
	const float Offset = FMath::Abs(HeldSeconds - Step.CloseSeconds);
	if (Offset <= Step.PerfectWindowSeconds)
	{
		return ESGAimGrade::Perfect;
	}
	return Offset <= Step.GoodWindowSeconds ? ESGAimGrade::Good : ESGAimGrade::Miss;
}

float USGAimRing::GetOuterScale() const
{
	const FSGAimRingStep* Step = CurrentStep();
	if (!Step)
	{
		return 1.0f;
	}
	if (Phase != EPhase::Closing)
	{
		return Step->StartScale; // waiting: the outer ring sits at its start size
	}
	// Linear in time, so "how far the rings are apart" reads directly as "how early you are".
	// It keeps shrinking past 1 (inside the inner ring) to show a late release.
	const float T = Elapsed / Step->CloseSeconds;
	return FMath::Max(Step->StartScale - (Step->StartScale - 1.0f) * T, 0.0f);
}

void USGAimRing::GetBands(float& OutPerfect, float& OutGood) const
{
	OutPerfect = OutGood = 0.0f;
	if (const FSGAimRingStep* Step = CurrentStep())
	{
		// Convert the time windows into radius: the outer ring moves (StartScale - 1) per CloseSeconds.
		const float ScalePerSecond = (Step->StartScale - 1.0f) / Step->CloseSeconds;
		OutPerfect = Step->PerfectWindowSeconds * ScalePerSecond;
		OutGood = Step->GoodWindowSeconds * ScalePerSecond;
	}
}

ESGAimGrade USGAimRing::GetFinalGrade() const
{
	ESGAimGrade Worst = ESGAimGrade::Perfect;
	for (const ESGAimGrade Grade : Grades)
	{
		Worst = FMath::Min(Worst, Grade);
	}
	return Grades.Num() > 0 ? Worst : ESGAimGrade::Good;
}

float USGAimRing::GetFinalMultiplier() const
{
	if (!Config || Grades.Num() == 0)
	{
		return 1.0f; // no ring ran: a plain hit
	}
	float Sum = 0.0f;
	for (const ESGAimGrade Grade : Grades)
	{
		Sum += Config->GetTuning(Grade).DamageMultiplier;
	}
	return Sum / Grades.Num();
}
