# 2026-11-26 · 11 · Battle stages + E33-style shatter transition (M2 task 2b, owner design change)

## Task
Owner request (2026-11-26): instead of in-room arenas, a few dedicated battle **stages** (one normal, one boss arena), reached through an E33-like transition. Enemies come from the touched enemy's formation, and the free-roam level is not one-to-one with the stages. See [decision 0005](../decisions/0005-battle-stages.md).

## Result (builder-verified in PIE)
- **Stage levels:** `/Game/_SG/Maps/Stages/L_SG_Stage_Normal` (2400², style C walls, 2 tiers, ceiling, 5 lights, props) and `L_SG_Stage_Boss` (3200², dark style B with gold trim, 7 lights, more props, camera pulled back). Both were duplicated from the engine Basic template, so they're non–World Partition. Global lighting was stripped, and each has an `ARENA_Stage`.
- **Flow:** touch → controls lock → transition covers → stage streams in at (0, 200000, 0) as a level instance (about 0.85 s) → hero snapped, units spawned, arena camera + sway → reveal → stub fight → cover → hero returned exactly to the touch spot, stage unloaded, encounter defeated → reveal → exploration.
- **Verified:**
  - Room 03 → normal stage (Siege Lv1).
  - Room 05 → normal stage (3 minions Lv2), screenshot shows the correct framing.
  - The boss test formation → boss stage automatically (boss Super Lv3 on the boss spot, HP 132), screenshot.
  - Hero return position exact.
- **Shatter transition:** `M_SG_TransitionShatter` (post-process, one HLSL Custom node) + `USGShatterTransition` + `BP_SGTransition_Shatter`, set as the default transition (cover 1.0 s, reveal 0.8 s). Screenshots mid-cover show cracks, then shards sliding apart and falling. A second version adds a warped grid and random diagonal flips so the shards look less like a grid. It compiles, but the final look was **not yet reviewed** (screenshots `sh4`/`sh5` taken but not inspected before the session's usage limit).

## Changed
- **New C++:** `SG/Battle/SGBattleTransition.h/.cpp`, `SG/Battle/SGShatterTransition.h/.cpp`.
- **Rewritten:** `SG/Battle/SGBattleSubsystem.h/.cpp` (phase state machine, stage streaming, return transform).
- `SGBattleSettings`: stages, stage location, transition class, cover/reveal seconds. `CameraBlendSeconds` removed.
- `SGBattleFormation`: `Stage` field.
- `SGEncounter`: `Arena` field removed.
- **Content:** two stage maps, `DA_Formation_BossTest` (placeholder), `M_SG_TransitionShatter`, `BP_SGTransition_Shatter`.
- `L_SG_Dungeon01`: in-room arenas removed. All 186 actors `bIsSpatiallyLoaded=false` (173 changed) so the dungeon can't stream out while the hero is at the stage.
- `Config/DefaultGame.ini`: GameFeatureData asset-manager rule (stops the Message Log popup), stage defaults, battle settings.

## Mistakes fixed during the task
- Stage point lights were set to 20,000–25,000 **candelas** (the default is 8), so the stages rendered pure white in PIE. Now 30 cd and Movable (this also fixes the overlapping-stationary-light warning).
- The editor-world capture hid the brightness problem (different exposure). Only PIE captures count for lighting.

## Placeholders / known issues
- Fight is still the 4 s stub.
- The Boss Test formation is a placeholder until Q2 (boss model) is answered.
- 348 orphaned files under `Content/__ExternalActors__/LocomotionAnimPack` (pack no longer present). Owner may delete them.

## Next
M2 task 3 (turn queue), task 4 (actions + damage + menu), task 5 (win/lose + game-over screen + UI).
