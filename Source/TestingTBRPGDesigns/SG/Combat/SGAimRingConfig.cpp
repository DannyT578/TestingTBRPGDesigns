#include "SG/Combat/SGAimRingConfig.h"

#define LOCTEXT_NAMESPACE "SGAimRing"

USGAimRingConfig::USGAimRingConfig()
{
	// Defaults for a new asset: one ring, and a clear reward ladder. A Miss still hits (weakly) so a
	// fumbled input never wastes the whole turn.
	Rings.AddDefaulted();

	Perfect.DamageMultiplier = 1.5f;
	Perfect.HitstopSeconds = 0.09f;
	Perfect.ShakeAmplitude = 1.2f;
	Perfect.ShakeSeconds = 0.3f;
	Perfect.Label = LOCTEXT("Perfect", "PERFECT!");
	Perfect.Color = FLinearColor(1.0f, 0.82f, 0.25f);

	Good.DamageMultiplier = 1.0f;
	Good.HitstopSeconds = 0.04f;
	Good.ShakeAmplitude = 0.5f;
	Good.ShakeSeconds = 0.2f;
	Good.Label = LOCTEXT("Good", "Good");
	Good.Color = FLinearColor(0.35f, 0.85f, 0.65f);

	Miss.DamageMultiplier = 0.5f;
	Miss.Label = LOCTEXT("Miss", "Miss");
	Miss.Color = FLinearColor(0.7f, 0.7f, 0.7f);
}

const FSGAimGradeTuning& USGAimRingConfig::GetTuning(ESGAimGrade Grade) const
{
	switch (Grade)
	{
	case ESGAimGrade::Perfect: return Perfect;
	case ESGAimGrade::Good:    return Good;
	default:                   return Miss;
	}
}

#undef LOCTEXT_NAMESPACE
