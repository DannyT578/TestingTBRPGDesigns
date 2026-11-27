#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "SGDamageEffect.generated.h"

/**
 * Instant GameplayEffect that runs USGDamageExecution. Defined in C++ so the damage path works
 * without any asset setup; a GE_ Blueprint subclass can extend it later (e.g. add a GameplayCue
 * for hit VFX, or tags) without touching code.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	USGDamageEffect();
};
