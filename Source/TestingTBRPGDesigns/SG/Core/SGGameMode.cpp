#include "SG/Core/SGGameMode.h"

#include "SG/Core/SGPlayerController.h"

ASGGameMode::ASGGameMode()
{
	// Safe C++ default so the class works even without a Blueprint subclass.
	// BP_SGGameMode overrides both (it points DefaultPawnClass at BP_SGHero).
	PlayerControllerClass = ASGPlayerController::StaticClass();
}
