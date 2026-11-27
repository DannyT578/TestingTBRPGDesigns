# 2026-11-25 · 03 · Asset inventory + 5.8 compatibility (M0 task 3)

## Task
Inventory what is actually in `/Content` before anything is used, check whether the packs work in UE 5.8, and audit the old prototype work (`TurnBasedGameSystems`, `TurnBasedTestingMap`, `BattleCameraSwayModifier`) for keep/delete.

## Result
- `docs/ASSET_INVENTORY.md` now has a full inventory: per-pack asset counts, the concrete meshes, skeletons and animations for hero, beast and enemies, VFX candidates, a 5.8 load check, and the reinstall list.
- **All 13 packs load in UE 5.8.1.** 733 assets were loaded with 0 failures. The log shows only two harmless issues, both in assets we won't use.
- The keep/delete proposal for the old work was presented to the owner. Nothing was deleted in this task.

How to reproduce the load check: open any listed asset in the Content Browser. Or check **Window → Output Log** after opening `SciFiStationExampleMap`: no `LogLinker` errors except the `ThirdPersonOverview` tutorial Blueprint.

## Changed
- `/docs/ASSET_INVENTORY.md`: filled in the load check, counts and contents sections.
- No game content or code changed.

## Design decisions
- **Inventory from the asset registry, not folder browsing.** Queries by class (SkeletalMesh, AnimSequence, NiagaraSystem…) give exact counts and paths. Pack folder layouts vary (e.g. Paragon Minions' animations live under `Down_Minions/` for both Dawn and Dusk meshes), so guessing from folder names would have been wrong.
- **Compatibility tested by loading, not by Fab metadata.** Fab says 4 packs have no 5.8 build, but UE loads assets saved in older engine versions. Loading every relevant asset and reading the log is the real test.
- **Old work audited by references.** `get_referencers` / `get_dependencies` show exactly what breaks if something is deleted (e.g. `Lvl_ThirdPerson` has placed `PrimeHelix` and `EnemySpawnPosition_FR` actors, and `DefaultEngine.ini` points the global default GameMode at the old `BattleGameMode`).

## UE concepts used
- **Asset Registry:** the editor's index of every asset (class, path, tags, dependencies), queryable without loading assets.
- **Soft vs hard references:** a map's placed actors are hard references to their Blueprint classes. Deleting the class leaves broken actors in the map.
- **Cascade vs Niagara:** two particle systems. Cascade (`ParticleSystem`) is legacy, Niagara is current. Paragon FX are Cascade.
- **External actors (`__ExternalActors__`):** with One File Per Actor (World Partition), each placed actor is its own `.uasset`, which is why `Lvl_ThirdPerson` depends on dozens of files.

## Placeholders
- Hero = Manny (`SKM_Manny_Simple`) until a hero model is chosen.

## Known issues / next steps
- Owner to approve the keep/delete list for the old work and the four candidate packs (AbsorbtionFX, FXVarietyPack, FreeAnimationLibrary, Stone_Golem).
- `FreeAnimationLibrary` uses its own copy of `SK_Mannequin`, so it may need retargeting. Check in M2.
- Next: M0 task 4, GAS guide plus README / ARCHITECTURE / GLOSSARY / QUESTIONS / decision 0001.
