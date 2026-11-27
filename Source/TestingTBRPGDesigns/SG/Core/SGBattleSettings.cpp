#include "SG/Core/SGBattleSettings.h"

#include "SG/Battle/SGBattleCameraSwayModifier.h"
#include "SG/Battle/SGBattleTransition.h"

USGBattleSettings::USGBattleSettings()
{
	// Lists the page under the "Game" section of Project Settings.
	CategoryName = TEXT("Game");

	// Code defaults; content defaults (which stage levels) live in DefaultGame.ini so C++ never
	// hard-codes content paths.
	BattleCameraModifierClass = USGBattleCameraSwayModifier::StaticClass();
	TransitionClass = USGBattleTransition::StaticClass();
}
