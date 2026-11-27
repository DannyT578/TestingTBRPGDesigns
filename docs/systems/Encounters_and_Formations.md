# System: Encounters & Formations

> Built in M1 task 3; battle data added in M2, stage choice in M2 (decision 0005), clip playback in M3. Verified against the source on 2026-11-26. Related: [Battle Flow](Battle_Flow.md) · [Exploration & Input](Exploration_and_Input.md) · [ARCHITECTURE](../ARCHITECTURE.md) · decision [0003](../decisions/0003-enemy-formation-encounter-split.md) · learning note [Data Assets vs DataTables](../learning/Data_Assets_vs_DataTables.md)

## Purpose
Defines **what** enemies exist, **who** you fight in a battle, and **where/how** you meet them while exploring. Built around the owner's design: the free-roam enemy you touch points at a **battle formation**, and the same free-roam model can lead to entirely different formations.

## Where it lives

| Piece | Kind | Path |
| --- | --- | --- |
| `USGEnemyDefinition` | C++ Primary Data Asset | `SG/Data/SGEnemyDefinition.h/.cpp` |
| `USGBattleFormation`, `FSGFormationSlot` | C++ Primary Data Asset + struct | `SG/Data/SGBattleFormation.h/.cpp` |
| `ASGEncounter` | C++ actor | `SG/Encounters/SGEncounter.h/.cpp` |
| `DA_Enemy_SiegeMinion`, `_MeleeMinion`, `_RangedMinion`, `_SuperMinion` | Data assets | `/Game/_SG/Enemies/Definitions/` |
| `DA_Formation_Intro`, `DA_Formation_Ambush`, `DA_Formation_BossTest` (placeholder, Q2) | Data assets | `/Game/_SG/Data/Formations/` |
| `ASGEnemyUnit` | C++ combat unit spawned from a formation slot | `SG/Characters/SGEnemyUnit.h/.cpp` |
| `BP_SGEncounter` | Blueprint | `/Game/_SG/Enemies/` |
| `ENC_Room03_Intro`, `ENC_Room05_Ambush` | Placed actors | `L_SG_Dungeon01`, outliner `Gameplay/Encounters` |

```mermaid
flowchart LR
    ENC[ASGEncounter<br/>placed in level] -- FreeRoamAppearance --> ED1[DA_Enemy_SiegeMinion]
    ENC -- Formation --> F[DA_Formation_Ambush]
    F -- slot 0, Lv2 --> ED2[DA_Enemy_MeleeMinion]
    F -- slot 1, Lv2 --> ED3[DA_Enemy_RangedMinion]
    F -- slot 2, Lv2 --> ED4[DA_Enemy_SuperMinion]
```

## How it connects
1. In the editor, `ASGEncounter::OnConstruction` applies `FreeRoamAppearance` to its mesh (`USGEnemyDefinition::ApplyToMesh`), so you see the enemy idling while placing it.
2. At runtime the hero walks into `TouchTrigger`, which calls `NotifyActorBeginOverlap`. If the other actor is the player's `ASGHeroCharacter`, the encounter calls `USGBattleSubsystem::StartBattle(this, PlayerController)`. See [Battle Flow](Battle_Flow.md).
3. The battle flow streams in the formation's **stage** (or the default normal/boss stage) and spawns one `ASGEnemyUnit` per slot at the stage arena's spot for `ArenaSlot`, calling `InitFromDefinition(definition, level)`.
4. After a win the battle flow calls `ASGEncounter::MarkDefeated()`: it hides the actor, disables collision and broadcasts `OnDefeated`.

## Data and tuning

| What | Where |
| --- | --- |
| Enemy name, mesh, idle loop or Anim Blueprint, mesh offset | `DA_Enemy_*` → Identity / Visuals |
| Base stats and growth per level | `DA_Enemy_*` → Stats (`BaseStats`, `StatGrowthPerLevel`) |
| Battle clips: attack (+ impact time), hit reaction, death | `DA_Enemy_*` → Battle. Additive hit reactions are fine ([0006](../decisions/0006-clip-anim-instance.md)) |
| Who's in a battle, each one's **level**, **arena slot**, optional **boss**, the **stage** | `DA_Formation_*` |
| What a placed enemy looks like / which battle it starts | the placed actor's Details → Encounter → Free Roam Appearance / Formation |
| Touch distance | the placed actor's `TouchTrigger` capsule radius / half-height |

Validation: saving a formation (or right-click → **Asset Actions → Validate**) reports these errors:
- No enemies and no boss
- More than 8 regular enemies (Bible limit, `USGBattleFormation::MaxRegularEnemies`)
- A slot without an enemy
- Two enemies on the same arena slot
- `bHasBoss` set without a boss

## Lifecycle
Definitions and formations are assets that load with whatever references them. Encounters live with the level. `bDefeated` is runtime-only and is **not saved**: reloading the level brings every enemy back. Respawn rules are still open (QUESTIONS Q5).

## Extending it
- **New enemy type:** right-click → Miscellaneous → Data Asset → `SGEnemyDefinition`. Set name, mesh, idle, and `MeshOffset` (Paragon meshes face +Y, so yaw −90).
- **New battle:** create a `SGBattleFormation` asset and fill the Enemies array (enemy + level + unique arena slot).
- **New free-roam enemy:** drag `BP_SGEncounter` into the level, set Free Roam Appearance and Formation, and rotate it to face the approach.
- **New stage for a battle:** set the formation's `Stage` (empty = Project Settings default; bosses use the boss stage).

## Gotchas
- Appearance and formation are independent on purpose. A Siege minion can start a battle with no Siege minion in it.
- The encounter's origin is on the floor and the trigger extends below it. That's intended: the mesh stays at the origin.
- Paragon Minions have no Animation Blueprints, so definitions use a looping `IdleAnimation` (`AnimClass` overrides it when set). In battle the clips play through `USGClipAnimInstance`, because Paragon hit reactions are **additive** and single-node playback can't play them.
- Stats at level L = `BaseStats + StatGrowthPerLevel × (L − 1)`.
