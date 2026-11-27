# Enemies and Boss

**Purpose (M7):**
- Three Mesoamerican-machine minion variants, plus a Sentinel. Each has its own **parry rhythm**: a weighted repertoire of attack montages.
- A **multi-phase boss**: it changes how it fights, how it looks and how hard it hits at half health.

Built in M7 (2026-11-27).

## The roster (owner Q2: builder decision, see QUESTIONS)

| Enemy | Asset | Base model | Reskin | Attacks (weight) → rhythm |
| --- | --- | --- | --- | --- |
| **Jade Lancer** | `DA_Enemy_MeleeMinion` | Melee minion | `MI_SG_Minion_Jade` (jade body, jade glow) | Quick Strikes (2): 2 fast blows · **Feinting Thrust** (1): two quick blows, then a **slowed (×0.55) wind-up**, so the third hit comes late |
| **Obsidian Slinger** | `DA_Enemy_RangedMinion` | Ranged minion | `MI_SG_Minion_Obsidian` (black, orange glyphs) | Dark Shot (1): one orb · **Twin Volley** (1): two orbs fired fast (×1.4) |
| **Gilded Bulwark** | `DA_Enemy_SiegeMinion` | Siege minion | `MI_SG_Minion_Gold` | Cannon Salvo (2): 3 orbs · **Shield Slam** (1): one heavy melee blow (×1.2 damage) |
| Quetzal Sentinel | `DA_Enemy_SuperMinion` | Super minion | `MI_SG_Minion_Quetzal` (teal) | Serpent Combo (1): 3 blows |
| **Xolotl Engine** (boss) | `DA_Enemy_Boss_XolotlEngine` | Super minion ×1.35 | `MI_SG_Boss_Phase1` (obsidian + gold) → `MI_SG_Boss_Phase2` (blood-red glow) | Phase 1: **Obsidian Cascade** (2): 4 blows, the last one slowed · Serpent Combo (1). Phase 2 (≤50% HP): **Frenzied Fury** (3): **5 fast blows** (×1.3–1.4) with a slow finisher · Obsidian Cascade (1) |

- **Boss stats:** 520 HP, 24 ATK, 15 DEF, 9 SPD, 120 XP per level.
- **Phase 2 adds** +6 ATK and +4 SPD, so it overtakes the hero in turn order. It also shows "IT AWAKENS", the announcement "glyphs blaze red…", a camera shake and a red burst.
- **Asset names:** the asset files keep their M1 names (`DA_Enemy_MeleeMinion`…). Only the display names changed, so formations and encounters didn't need re-linking.

## Where it lives

| Piece | Where | Role |
| --- | --- | --- |
| `FSGEnemyAttack`, `FSGBossPhase`, `Attacks`, `Phases`, `MaterialOverrides` | `SG/Data/SGEnemyDefinition.h` | The data |
| `ASGEnemyUnit::ChooseAttack` | `SG/Characters/SGEnemyUnit.cpp` | Weighted pick from the current phase's list (the latest phase that has a list wins) |
| `ASGEnemyUnit::TryEnterNextPhase` | same | Health ≤ threshold → swap materials, infinite Attack/Speed buffs, transition animation/VFX; returns the announcement |
| `USGBattleSubsystem::EnemyAct` / `HandleHealthChanged` | `SG/Battle/SGBattleSubsystem.cpp` | Picks the attack before acting ("Jade Lancer - Feinting Thrust!"); checks for a phase change after every hit on an enemy |
| `USGEnemyDefinition::ApplyToMesh` | `SG/Data/SGEnemyDefinition.cpp` | Applies the reskin. Free-roam encounters and battle units both use it, so they match |
| Montages | `/Game/_SG/Enemies/Montages/AM_SG_Lancer_Feint`, `_Slinger_Volley`, `_Bulwark_Slam`, `_Boss_Combo`, `_Boss_Fury` | Built by the commandlet (per-clip **play rate** sets the rhythm), then hand-tunable |
| Materials | `/Game/_SG/Enemies/Materials/MI_SG_*` | Instances of the Paragon minion materials: `TeamColor` (glow), `BaseColorDiv` (body tint), `Emissive_Scalar`, `BrightnessAdjust` |
| `DA_Formation_BossTest` | `/Game/_SG/Data/Formations/` | 2 Jade Lancers (Lv2) + the boss (Lv1), on `L_SG_Stage_Boss` |

## How a rhythm is built
A montage strings Paragon attack clips together. Per clip, the commandlet sets a **play rate**:
- **Slower (<1):** a longer wind-up, so the hit lands late. That's the "feint".
- **Faster (>1):** a flurry.

Each reaction window ends at the clip's estimated impact, converted to montage time: `segment start + impact / play rate`. Retime by hand in the montage editor, or edit the combo list in `SGBuildCombatContentCommandlet.cpp` and run with `-force -only=<montage>`.

## Extending it
- **New enemy:**
  1. Duplicate a definition and set the mesh and clips.
  2. Add a `MI_` reskin under `MaterialOverrides`.
  3. Fill `Attacks`.
  4. Reference it from a formation.
- **New boss phase:** add an entry to `Phases`, with a lower `HealthBelow` than the previous one. Phases are entered in order, at most one per hit.
- **Enemy targeting choices:** there is only one player unit today. `ChooseAttack` is the place for smarter AI later, such as picking by the hero's HP or the turn number.

## Gotchas
- **Material parameters are Paragon's:**
  - `TeamColor` is the glow.
  - `BaseColorDiv` *divides* the base texture, so a darker value **brightens** that channel. It's subtle on the dark Dusk textures.
  - Judge reskins on the model in PIE; the sphere thumbnails are meaningless with UV-mapped textures.
- **Phase buffs are infinite GEs on the boss.** They go away with the unit (battle end or retry). They are not timed buffs.
- **One phase per hit:** a single huge hit from 100% to 10% enters only phase 2; a phase 3 would trigger on the next hit.
- **The boss's capsule isn't scaled with its mesh** (×1.35). That's fine on the stage, since units don't move.
