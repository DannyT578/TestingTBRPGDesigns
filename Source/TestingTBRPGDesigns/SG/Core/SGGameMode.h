#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SGGameMode.generated.h"

/**
 * Game rules for Shadowbound Gulf levels.
 *
 * In M1 it only wires up which controller and pawn classes a level uses. The actual pawn
 * (BP_SGHero) is chosen in the Blueprint subclass BP_SGGameMode, so content can change without
 * recompiling. Battle flow deliberately does NOT live here: the Bible runs battles inside the
 * exploration level, and a GameMode is level-wide and singular, so battle flow gets its own
 * actor (ASGBattleManager, M2) that can be placed per arena.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASGGameMode();
};
