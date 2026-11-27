# 2026-11-25 · 07 · Encounters, formations + battle-mode stub (M1 task 3)

## Task
A visible enemy in the dungeon. Touching it switches the game into battle mode. Extended by the owner's design: a **free-roam enemy is tied to a battle FORMATION** (which enemies spawn in battle, at what level), and the same free-roam model can lead to entirely different formations. Room 03 tests the first touch, and room 05 tests the same model with a different formation.

## Result
- **C++ compiles clean** (first build, 0 warnings, 0 errors).
- **Data:**
  - Enemy definitions: `DA_Enemy_SiegeMinion`, `DA_Enemy_MeleeMinion`, `DA_Enemy_RangedMinion`, `DA_Enemy_SuperMinion` (Dusk meshes + idle loops).
  - `DA_Formation_Intro` = "Lone Siege Minion": Siege Lv1.
  - `DA_Formation_Ambush` = "Minion Ambush": Melee Lv2, Ranged Lv2, Super Lv2 (arena slots 0–2). Formation approved by the owner.
- **Level:** `ENC_Room03_Intro` and `ENC_Room05_Ambush` (both `BP_SGEncounter`, both showing the **Siege minion**) in folder `Gameplay/Encounters`, facing the room entrances.
- **Project settings:**
  - Editor startup map, game default map and global default GameMode are now `L_SG_Dungeon01` / `BP_SGGameMode`.
  - New page **Project Settings → Game → Shadowbound Gulf Battle** (`StubBattleDurationSeconds = 3`).
- **PIE, run by the builder** (hero teleported into the triggers; walking there by hand isn't possible over MCP):

  | Step | LogSG output |
  |---|---|
  | Touch room 03 enemy | `play mode -> Battle`, `Battle START (stub) … -> Lone Siege Minion: Siege Minion Lv1` |
  | +3.0 s | `Encounter … defeated.`, `play mode -> Exploration`, `Battle END (stub): victory.` |
  | Touch room 05 enemy (same model) | `Battle START (stub) … -> Minion Ambush: Melee Minion Lv2, Ranged Minion Lv2, Super Minion Lv2` |
  | +3.0 s | defeated → Exploration → END |
  | Stand on the defeated room 03 spot | nothing happens (correct: defeated encounters don't re-trigger) |

  No warnings or errors in the log. A PIE screenshot shows the Siege minion idling and facing the hero.
- **Not verified by the builder:** the orange on-screen formation text (it didn't appear in the one screenshot, which was taken in the first frames at about 8 FPS while the editor was busy), and walking into the enemies by hand. **Owner playtest:** walk into each enemy. The formation text should show top-left for 3 s, movement stops, then the enemy vanishes and you can move again.

## Changed
- **New C++** (`Source/TestingTBRPGDesigns/SG/`):
  - `Data/SGEnemyDefinition.h/.cpp`
  - `Data/SGBattleFormation.h/.cpp`
  - `Encounters/SGEncounter.h/.cpp`
  - `Battle/SGBattleSubsystem.h/.cpp`
  - `Core/SGBattleSettings.h/.cpp`
- **Modified C++:** `Core/SGPlayerController.h/.cpp` (play modes + context swapping), `TestingTBRPGDesigns.Build.cs` (+`DeveloperSettings`).
- **New content:**
  - `/Game/_SG/Enemies/BP_SGEncounter`
  - `/Game/_SG/Enemies/Definitions/DA_Enemy_*` (4)
  - `/Game/_SG/Data/Formations/DA_Formation_Intro`, `DA_Formation_Ambush`
- `L_SG_Dungeon01`: two encounter actors.
- `Config/DefaultEngine.ini`: startup map, default map, global GameMode. `Config/DefaultGame.ini`: battle settings (written when first saved from Project Settings).

## Design decisions
- **Three separate concepts: enemy type, formation, encounter.** Type = what an enemy *is* (reused everywhere). Formation = *who* you fight and at what level. Encounter = *where* you meet them and what you *see*. This implements the owner's "same free-roam model, different battle" directly: appearance and formation are two independent fields. Rejected: putting the formation on the enemy type (every Siege minion would always mean the same fight).
- **Primary Data Assets, not DataTables,** for enemies and formations. Each is a self-contained asset that other assets reference by pointer, with per-field editor UI and validation. DataTables win for big flat lists (they'll be used for stat curves / XP tables later).
- **Formation validation in `IsDataValid`.** More than 8 regular enemies, missing enemies, duplicate arena slots, or a boss flag without a boss show as errors when the asset is saved or validated (right-click → Asset Actions → Validate), not in the middle of a battle.
- **`USGBattleSubsystem` (World Subsystem) owns battle start/end.** It exists automatically per game world (no placing), and encounters reach it with `GetWorld()->GetSubsystem<>()`. M2 replaces the stub internals with the real battle without changing callers. Rejected: GameMode (a grab-bag), or a placed manager actor (easy to forget in a level). M2 will still add an arena actor for *positions*, which are level-specific.
- **The controller swaps context *sets* per play mode,** and stops the hero's velocity on entering battle. Removing input alone leaves the body sliding.
- **Developer Settings for the stub duration.** Not tied to any asset, but the "no magic numbers" rule still applies. It lives in Project Settings and `DefaultGame.ini`.
- **Encounter mesh is visual only; a larger trigger capsule handles touch.** The actor origin sits on the floor (z = 20), with the trigger extending half below it. That keeps the mesh at the actor origin without coupling `MeshOffset` to the capsule size.
- **Paragon minion meshes face +Y.** Their definitions use `MeshOffset` yaw −90, which is data, so other enemy packs can use their own offsets.
- **Defeated = hidden + no collision + `OnDefeated` event.** No respawn yet (QUESTIONS Q5). The flag is where respawn rules will plug in.

## UE concepts used
- `UPrimaryDataAsset`, `USTRUCT` arrays in the Details panel, `EditCondition`, `IsDataValid` / `FDataValidationContext`.
- `UWorldSubsystem` + `DoesSupportWorldType`, `FTimerManager`, `TWeakObjectPtr`.
- `UDeveloperSettings` (Config = Game, DefaultConfig).
- `NotifyActorBeginOverlap`, collision profiles (`OverlapAllDynamic`), `OnConstruction` for editor previews.
- `USkeletalMeshComponent::OverrideAnimationData` (single-node animation that also previews in the editor).
- Enhanced Input `AddMappingContext` / `RemoveMappingContext` at runtime.

## Mistakes made and fixed during the task
- **Encounters placed in the wrong level.** The editor restarted on its startup map (`Lvl_ThirdPerson`), and the first placement went there and was saved. Fixed: removed them and re-saved that level, placed them in `L_SG_Dungeon01`, and made the dungeon the startup map. The builder now checks `get_current_level` before placing actors.
- **Actors briefly faced the wrong way.** The MCP `set_actor_transform` tool resets rotation to 0 when only a location is passed (despite its docs). Always pass the full transform.

## Placeholders
- The battle itself is a 3-second stub: no arena, no units, no turns (M2).
- `BattleContexts` on `BP_SGPlayerController` is empty, so during battle the player has no input at all (M2 adds the menu context).
- On-screen debug text instead of UI.

## Known issues / next steps
- ~~Owner playtest (above).~~ **Done 2026-11-25: owner confirmed "playtest works".**
- Next: M1 task 4, the first system pages in `/docs/systems` (Exploration & Input, Encounters & Formations, Battle flow stub) and an ARCHITECTURE update. Then M1 is complete.
