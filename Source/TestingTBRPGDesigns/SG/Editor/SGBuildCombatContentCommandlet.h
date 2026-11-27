#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SGBuildCombatContentCommandlet.generated.h"

/**
 * Builds the M5 combat content that the editor tooling can't create: enemy combo montages with reaction
 * windows, the IA_Parry input action and its key mappings. Run with the editor CLOSED:
 *
 *   UnrealEditor-Cmd.exe <project>.uproject -run=SGBuildCombatContent [-force] [-report]
 *
 *   -report  only prints each source clip's length, existing notifies and estimated impact time
 *   -force   rebuilds montages that already exist (OVERWRITES hand-tuned windows)
 *
 * After it runs, the montages are ordinary assets: open them in the montage editor and drag or resize the
 * "SG Reaction Window" notifies. That hand tuning is the real authoring step; this only gives a sensible
 * first draft (window = WindowSeconds before each clip's estimated impact).
 *
 * Impact estimate: the moment the fastest-moving bone (component space, any bone but the root) peaks in
 * speed, searched in the middle of the clip. A swing is fastest as it lands, so this is a fair guess
 * for Paragon's attack clips, which carry no hit notifies of their own.
 *
 * Why a commandlet: the editor's MCP tools can't create montages or edit notifies. A commandlet is the
 * standard UE way to run editor code headless (cooks, fix-ups, batch imports).
 */
UCLASS()
class USGBuildCombatContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USGBuildCombatContentCommandlet();
	virtual int32 Main(const FString& Params) override;
};
