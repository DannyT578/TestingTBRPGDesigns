# 0005 · Battles happen on separate stage levels, entered through a transition

**Date:** 2026-11-26 · **Status:** accepted · **Supersedes:** the Bible's "battles run in an arena area of the same level (no map load)" and the in-room arenas built in M2 task 2 · System: [Battle Flow](../systems/Battle_Flow.md)

## Context
M2 task 2 staged battles inside the exploration rooms. The owner's playtest feedback (2026-11-26): the dungeon rooms all look alike, so a few dedicated battle **stages** would serve better long term:
- one stage for normal fights and a **boss arena stage** for the big fight;
- reached through an **E33-like transition**;
- the enemies come from the touched enemy's formation;
- the free-roam level doesn't need to be one-to-one with the stages.

## Options considered
1. **Keep in-room arenas.** No loading, but every room must be battle-ready, and stage art is tied to dungeon layout.
2. **Separate battle maps via level travel** (`OpenLevel`). Full isolation, but the exploration level unloads. Its state (defeated enemies, hero position) then needs a save/restore system, and travel is slow.
3. **Stage levels streamed in as level instances** (`ULevelStreamingDynamic::LoadLevelInstance`) far away from the exploration space while a transition covers the screen. The exploration level stays loaded.

## Decision
Option 3.

## Why
- Stages are ordinary small maps (`/Game/_SG/Maps/Stages/`), authored once and reused by any exploration level and any formation.
- The exploration level is never unloaded, so defeated encounters and the hero's position survive with no save system.
- The stage loads in under a second (measured about 0.85 s in PIE) and the transition covers it.
- The formation chooses the stage (`USGBattleFormation::Stage`), with Project Settings defaults for normal and boss fights. No encounter or level changes are needed to retarget a fight.

## Consequences
- **Stages must not contain global lighting** (sun, sky atmosphere, sky light, fog, clouds). The exploration level provides those, and there can only be one of several of them per world. Stages use local lights only.
- **The exploration level must not stream itself out** while the hero is away (200 km off at the stage). All `L_SG_Dungeon01` actors are set `bIsSpatiallyLoaded = false`. Without this, World Partition could unload the dungeon and reset encounter state.
- `ASGEncounter::Arena` was removed. The arena actor now lives inside each stage level.
- The transition is a pluggable class (`USGBattleTransition`). The default is a fade; `BP_SGTransition_Shatter` is the E33-style glass shatter.

## Revisit when
- Exploration levels grow large enough to need World Partition streaming. Then the encounter state must move to a GameInstance subsystem or be marked always-loaded per actor.
- Battles need a stage that changes with the exploration location. Then the encounter can override the formation's stage.
