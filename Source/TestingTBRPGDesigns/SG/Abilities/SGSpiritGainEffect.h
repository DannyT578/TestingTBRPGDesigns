#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "SGSpiritGainEffect.generated.h"

/**
 * Instant GameplayEffect: adds SetByCaller(Data.SpiritGain) to Spirit (M5: parry and Perfect Defense rewards).
 *
 * A MODIFIER, not an execution like damage: the amount is decided by the caller (the reaction handler's
 * tuning) and nothing needs to be calculated from other attributes. M6's Spirit costs are the same thing
 * with a negative amount, applied as an ability cost.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGSpiritGainEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	USGSpiritGainEffect();
};
