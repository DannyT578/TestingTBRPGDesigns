# 2026-11-25 · 04 · Old-work cleanup + GAS guide + core docs (M0 task 4)

## Task
1. Carry out the owner-approved cleanup of the old prototype.
2. Write the GAS Guide (the Documentation agent's first job) and the core docs: README, ARCHITECTURE, GLOSSARY, QUESTIONS, decision records.

## Result
**Cleanup (approved 2026-11-25):**
- `Lvl_ThirdPerson`: removed the one old placed actor (`EnemySpawnPosition_FR`, which referenced the old `PrimeHelix` Blueprint) and saved. Nothing in the level references old work now.
- Font moved: `/Game/_SG/UI/Fonts/New_Orleans` (FontFace) and `New_Orleans_Font` (Font). The Font still links to its FontFace at the new path.
- Config (`Project Settings → Maps & Modes`): `EditorStartupMap` → `/Game/ThirdPerson/Lvl_ThirdPerson`, `GlobalDefaultGameMode` → `BP_ThirdPersonGameMode` (temporary until M1 adds `BP_SGGameMode`). `GameDefaultMap` was already `Lvl_ThirdPerson`.
- `/Game/TurnBasedGameSystems/` deleted (24 assets left after the font move). A reference check beforehand found no references from outside it.
- `/Game/Maps/TurnBasedTestingMap`: **not yet removed from disk** (see Known issues).

**Docs:** `learning/GAS_Guide.md`, `README.md`, `ARCHITECTURE.md`, `GLOSSARY.md`, `QUESTIONS.md`, `decisions/0001-stay-on-ue-5-8.md`, `decisions/0002-marketplace-packs-not-in-git.md`. `ASSET_INVENTORY.md` now marks the four extra packs as approved.

How to check: Content Browser has no `TurnBasedGameSystems` folder. `_SG/UI/Fonts` holds the font. **Edit → Project Settings → Maps & Modes** shows the new values. The editor opens on `Lvl_ThirdPerson` next launch.

Not PIE-tested: no gameplay yet.

## Changed
- Deleted: `/Content/TurnBasedGameSystems/**`, one external actor of `Lvl_ThirdPerson`.
- Moved: `New_Orleans`, `New_Orleans_Font` → `/Content/_SG/UI/Fonts/`.
- `/Config/DefaultEngine.ini`: `EditorStartupMap`, `GlobalDefaultGameMode`.
- New docs listed above. Removed `docs/learning/.gitkeep`, `docs/decisions/.gitkeep` (folders now have files).

## Design decisions
- **Deleted through the editor, not the file system.** Editor deletes update the asset registry and check references. Deleting `.uasset` files on disk while the editor runs can leave it holding stale objects.
- **Moved the font before deleting its folder.** A move leaves redirectors behind. Their only referencers were the widgets being deleted, so no fix-up was needed.
- **Template GameMode as interim global default.** The old `BattleGameMode` was about to be deleted. Pointing the global default at the template keeps the project launchable until M1 creates the SG GameMode.
- **GAS guide written against engine source.** Version-specific claims (duration types, GE components, `ATTRIBUTE_ACCESSORS_BASIC`, automatic `InitGlobalData()`, console command names, the `"Abilities"` Gameplay Debugger category) were grepped in `Engine/Plugins/Runtime/GameplayAbilities/Source` for 5.8.1.
- **Recorded the old stat table's columns before deleting it.** `BaseStatTable` had no rows but defined HP, SR, Attack, Defense, Speed, Luck. SR and Luck aren't in the Bible, so they went to QUESTIONS.md (Q3).

## UE / GAS concepts used
- Redirectors, reference checks before delete, Project Settings ↔ `DefaultEngine.ini`.
- GAS overview (see the guide).

## Placeholders
- `GlobalDefaultGameMode = BP_ThirdPersonGameMode` until M1.

## Known issues / next steps
- **`TurnBasedTestingMap.umap` is still on disk.** Two editor delete calls returned success, but the editor reloaded the map (it was the level open at session start) and kept the file. Per the Builder rules I stopped after two attempts. Nothing references it and it's no longer the startup map. Fix: delete `Content/Maps/TurnBasedTestingMap.umap` the next time the editor is closed (planned at the M2 C++ rename), or right-click → Delete in the Content Browser after a restart.
- While moving the font, the old `PartyWidgetSlot` widget logged "Accessed None … Unit" from its design-time script. That widget is now deleted, so no follow-up.
- M0 is complete after this task. Next: M1, Exploration skeleton.
