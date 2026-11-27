# Asset Inventory

> Status: **complete for M0** (2026-11-25). Every count and load result below comes from the editor's asset registry and from loading the assets in UE 5.8.1, not from the pack descriptions.

## Reinstall list (packs are NOT in git)

The marketplace packs are excluded from git (see [the source-control work log](_worklog/2026-11-25_01_source-control.md)). After a fresh clone, or if a pack folder gets damaged, reinstall each one from Fab into this project. Each must land in the `/Content` folder named below, because our assets reference them by that path.

**How to reinstall:** in the editor open **Window → Fab**, find the listing in **My Library**, click **Add to Project**, pick this project. Or open the Fab URL and use **Add to My Library** first.

| `/Content` folder | Fab listing | Seller | Fab build used | Role in Shadowbound Gulf | Fab URL |
| --- | --- | --- | --- | --- | --- |
| `ParagonRampage/` | Paragon: Rampage | Epic Games | UE 5.8 | Beast stand-in (Rougarou) | https://www.fab.com/listings/0807cf74-08fd-4a33-8c8d-f33c9439fb1f |
| `ParagonMinions/` | Paragon: Minions | Epic Games | UE 5.8 | Enemies + boss (Mesoamerican reskin) | https://www.fab.com/listings/039ea035-9360-4e76-ad06-5d3a92da6f65 |
| `ModularSciFiStation/` | Modular SciFi Station | Martin Milz | **UE 5.7** (no 5.8 build) | Cyber-lab dungeon kit | https://www.fab.com/listings/0667e321-31a7-40ed-b85c-6db5bbc4366b |
| `SF_Shrine_V5/` | Sci-Fi Shrine props VOL 5 | ILEP STUDIOS | **UE 5.7** (no 5.8 build) | Temple-tech props | https://www.fab.com/listings/d94f5e26-23ac-439a-8378-ffee4a9bcb50 |
| `Scrapopolis/` | Scrapopolis - Steampunk village | ARK.KRA | UE 5.8 | Environment dressing | https://www.fab.com/listings/fa19fa3a-62e4-4528-82dc-19bc66521f3b |
| `SplineEffect2/` | Dynamic Spline FX 2 | Coreb Games | **UE 5.5** (newest offered) | Shadow tether | https://www.fab.com/listings/ea38f9a0-d5f6-4a52-a83b-6f681ed49bcb |
| `Mixed_Magic_VFX_Pack/` | Mixed Magic - Spell VFX Pack | Ugur VFX Studios | UE 5.8 | Spell / skill VFX | https://www.fab.com/listings/da3e48f2-d703-4233-b667-d3f57a4c787a |
| `Vefects/` | Stylized Fire VFX | Vefects | UE 5.8 | Fire VFX | https://www.fab.com/listings/d2855faa-e4df-4acd-8f08-07dd5933d276 |
| `RPGEnvironmentVFX/` | RPG - Crafting & Environment VFX | VRhinoFX | UE 5.8 | Ambient VFX (fireflies, glow) | https://www.fab.com/listings/a5077033-9401-4b9b-9b31-031d81140604 |
| `AbsorbtionFX/` | Absorption FX | SHOGUN GAMES | UE 5.8 | Approved: beast summon/dismiss | https://www.fab.com/listings/81550176-a90e-4e07-8817-c8d1a1d3884b |
| `FXVarietyPack/` | FX Variety Pack | Kakky | UE 5.8 | Approved: hit / impact VFX | https://www.fab.com/listings/53531e17-369f-4bba-b493-8588f0dec07b |
| `FreeAnimationLibrary/` | Free Animation Library | voxel vision | UE 5.8 | Approved: hero animations | https://www.fab.com/listings/481ef75b-892b-424f-a213-f1cc058c9c19 |
| `Stone_Golem/` | Stone Golem | buxoided | **UE 5.7** (no 5.8 build) | Approved: boss alternative | https://www.fab.com/listings/89b16c3a-47ea-486e-ac09-bc2237af93f9 |

**Bold** builds have no UE 5.8 version on Fab. They were loaded in 5.8.1 anyway; see [UE 5.8 load check](#ue-58-load-check). All of them work.

The last four packs weren't in the Project Bible's asset list. The owner approved all four on 2026-11-25.

### When you add a new pack
1. Add its folder to `.gitignore` under the marketplace section.
2. Add a row to the table above.

## Tracked in git (no reinstall needed)

| `/Content` folder | Source | Role |
| --- | --- | --- |
| `Characters/` | UE Third Person template (Manny/Quinn) | Hero placeholder |
| `LevelPrototyping/` | UE Third Person template | Greybox meshes/materials |
| `ThirdPerson/`, `Input/` | UE Third Person template | Template character + Enhanced Input assets |
| `_SG/` | This project | All Shadowbound Gulf content (created from M1 on) |

## UE 5.8 load check

Method: every skeletal mesh, static mesh, Niagara system, Blueprint, animation sequence and montage in the packs below was loaded in the 5.8.1 editor. Then the output log was searched for linker, material and Niagara errors.

| Pack | Assets loaded | Failed | Log issues |
| --- | --- | --- | --- |
| ModularSciFiStation (5.7 build) | 167 | 0 | `ThirdPersonBP/ThirdPersonOverview` (a leftover tutorial Blueprint) references the removed `IntroTutorials` module and won't load. Unused by us, harmless. |
| SF_Shrine_V5 (5.7 build) | 10 | 0 | none |
| Stone_Golem (5.7 build) | 8 | 0 | none |
| SplineEffect2 (5.5 build) | 21 | 0 | none |
| ParagonRampage | 196 | 0 | `Materials/Rocks/M_Rock_To_Throw` fails to compile for SM6 and falls back to the default material. Only the Rip-N-Toss rock uses it, and we don't. |
| AbsorbtionFX | 12 | 0 | none |
| ParagonMinions (Dusk minions) | 8 | 0 | none |
| Mixed_Magic_VFX_Pack | 38 | 0 | none |
| Vefects | 73 | 0 | none |
| RPGEnvironmentVFX | 29 | 0 | none |
| Scrapopolis | 41 | 0 | none |
| FreeAnimationLibrary | 130 | 0 | none |

**Conclusion:** no installed pack is incompatible with UE 5.8.1, and none needs a 5.7 migration. If an older install failed for you, it was probably the Fab install step for packs that have no 5.8 build, not the assets themselves.

## Pack contents (what we will actually use)

Counts per pack (asset registry, recursive):

| Pack | Skel. meshes | Skeletons | Anim seqs | Montages | Niagara | Cascade | Static meshes | Materials | Blueprints | Maps |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ParagonRampage | 4 | 2 | 148 | 4 | 0 | 67 | 38 | 119 | 2 | 3 |
| ParagonMinions | 27 | 14 | 344 | 0 | 0 | 265 | 162 | 355 | 0 | 2 |
| Characters (Manny/Quinn) | 2 | 1 | 97 | 1 | 0 | 0 | 0 | 1 | 4 | 0 |
| FreeAnimationLibrary | 1 | 1 | 129 | 0 | 0 | 0 | 0 | 4 | 0 | 1 |
| Stone_Golem | 1 | 1 | 7 | 0 | 0 | 0 | 0 | 1 | 0 | 1 |
| ModularSciFiStation | 1 | 1 | 7 | 0 | 0 | 1 | 147 | 6 | 12 | 1 |
| SF_Shrine_V5 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 10 | 0 | 1 |
| Scrapopolis | 0 | 0 | 0 | 0 | 1 | 0 | 40 | 13 | 0 | 2 |
| SplineEffect2 | 0 | 0 | 0 | 0 | 18 | 0 | 2 | 14 | 1 | 1 |
| AbsorbtionFX | 0 | 0 | 0 | 0 | 10 | 0 | 1 | 5 | 1 | 1 |
| Mixed_Magic_VFX_Pack | 1 | 1 | 1 | 0 | 27 | 1 | 8 | 17 | 1 | 1 |
| Vefects | 1 | 1 | 25 | 0 | 41 | 0 | 6 | 15 | 0 | 6 |
| RPGEnvironmentVFX | 0 | 0 | 0 | 0 | 22 | 0 | 7 | 23 | 0 | 2 |
| FXVarietyPack | 0 | 0 | 0 | 0 | 0 | 21 | 31 | 40 | 23 | 1 |
| LevelPrototyping | 0 | 0 | 0 | 0 | 1 | 0 | 13 | 4 | 3 | 0 |

"Cascade" = `ParticleSystem`, UE's legacy particle system. It still renders in 5.8, but new effects are Niagara. Paragon's FX are all Cascade. We use them only as references, or convert what we need.

### Hero placeholder (Cajun hero): Manny
- Mesh: `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` (Quinn: `SKM_Quinn_Simple`), skeleton `SK_Mannequin`.
- 97 template animations (idle/walk/run/jump, pistol). The only montage is `MM_Pistol_Fire_Montage`.
- `FreeAnimationLibrary` (129 sequences) ships its own copy of `SK_Mannequin` under `/Game/FreeAnimationLibrary/Demo/...`. Its animations will need retargeting (or a skeleton-compatibility setting) to play on our Manny. That is checked in M2 when the first hero attack is needed.

### Beast stand-in (Rougarou): Paragon Rampage
- Mesh: `/Game/ParagonRampage/Characters/Heroes/Rampage/Meshes/Rampage`, skeleton `Rampage_Skeleton`. Alternative skins: `Rampage_Redneck`, `Rampage_Elemental`, `Tough_LP_Master_ForVariants_Test` (own skeleton).
- Montages: `Attack_Biped_Melee_A/B/C_Montage`, `LevelStart_Montage`.
- Animations most relevant to the beast's role:
  - **Summon / eruption:** `LevelStart`, `Respawn`, `Emote_Master_Roar_T3`, `Ability_Enrage_Start`
  - **Dismiss:** `Recall`
  - **Attacks:** `Attack_Biped_Melee_A/B/C`, `Attack_Melee_A/B/C`, `Ability_GroundSmash_Start/Loop/End`, `Ability_RMB_Smash`, `Ability_RMB_Smash_InAir` (best base for the leap-over attack)
  - **Support / buff:** `Ability_Energize`, `Cast`
  - **Hit reacts:** `HitReact_Front/Back/Left/Right`, `KnockBack`, `Stun_Start/Idle`, `Death_A`
  - **Idle:** `Idle`, `Idle_Biped`, `IdleBreak`
- Missing (as the Bible expects): a **parry/cover** step-in-front and a true **leap-over** attack. Animation side track from M3. **Placeholder since M5:** `KnockBack` (full-body) plays as the cover block.
- **Used since M3** (`BP_SGBeast_Rougarou`): `Idle`, `Ability_Enrage_Start` (summon), `Attack_Melee_A` (leap strike), `HitReact_Front` (additive flinch).
- **All four `HitReact_*` clips are additive** (mesh-space rotation offset), like every minion hit reaction. Only `KnockBack*` and `Stun_*` are full-body. Additive clips play through `USGClipAnimInstance` ([0006](decisions/0006-clip-anim-instance.md)).

### Beast VFX (M3)
- ~~Tether: Dynamic Spline FX 2 `/Game/SplineEffect2/Niagara/NS_Spline8` on the beast's `TetherFX`~~. Removed 2026-11-27 when the tether became a floor decal. The pack is now unused. All 18 `NS_Spline*` systems expose the same two user parameters, `User.Spline` (spline data interface) and `User.Speed`, so any of them can be swapped in.
- Eruption burst: Mixed Magic `/Game/Mixed_Magic_VFX_Pack/VFX/NS_Dark_Owner_Cast_Spell`. Other dark candidates: `NS_Dark_Mist`, `NS_Dark_Solo_Impact`, AbsorbtionFX `NS_Absorption_Black` / `_Purple`, Vefects `NS_Stylized_Fire_*_Dark`.

### Enemies + boss: Paragon Minions
Skeletal meshes (Dusk = darker set, Dawn = lighter set, same skeletons):

| Mesh | Path | Animation folder |
| --- | --- | --- |
| `Minion_Lane_Siege_Dusk` (Bible's base) | `.../Minions/Dusk_Minions/Meshes/` | `Down_Minions/Animations/Siege`: `Fire_A/B/C`, `Fire_Planted(_B)`, `MeleeAttack_A`, hit reacts, 8 deaths, `Stun` |
| `Minion_Lane_Melee_Dusk` (+ `_Core_`) | `.../Dusk_Minions/Meshes/` | `Down_Minions/Animations/Melee`: `Attack_A–E` with SetA/SetB variants, 5 deaths, hit reacts |
| `Minion_Lane_Ranged_Dusk` (+ `_Core_`) | `.../Dusk_Minions/Meshes/` | `Down_Minions/Animations/Ranged`: `Fire_A/B`, `Melee_Combo_A–F`, hit reacts, deaths |
| `Minion_Lane_Super_Dusk` (+ `_Core_`) | `.../Dusk_Minions/Meshes/` | `Down_Minions/Animations/Super`: `Attack_A–G_Dusk`, 5 deaths, hit reacts, `KnockUp` |
| `Prime_Helix` | `.../Minions/Prime_Helix/Meshes/` | `Prime_Helix/Animations`: `Attack_Special_1/2/3`, `Spawn`, `Spawn_Fall`, `Death`, hit reacts |
| `Buff_Red/Black/Blue/Green/White` (jungle creatures) | `.../Characters/Buff/...` | Red: `Attack_SmallCombo`, `Attack_BigSmash`, `Attack_Uppercut`, punches. White: `Melee_Attack_01–06_A` |

Good multi-hit candidates for parry rhythms: Melee `Attack_A–E` sets, Ranged `Melee_Combo_A–F`, Super `Attack_A–G`, Buff_Red `Attack_SmallCombo`. Strong boss candidates: `Minion_Lane_Super_Dusk` (largest lane minion, 7 attacks) or `Prime_Helix` (special attacks plus a spawn-fall entrance). Roles get decided before M7.

There are no montages in the pack. We build `AM_` montages under `/Content/_SG/Enemies/Montages/` from these sequences (M5, generated by the `SGBuildCombatContent` commandlet, then hand-tuned):
- `AM_SG_Siege_Combo`: `Fire_A` → `Fire_B` → `Fire_C` (3 orb shots; all three clips are **additive** over `Idle`)
- `AM_SG_Melee_Combo`: `Attack_A` → `Attack_B` (2 hits)
- `AM_SG_Ranged_Shot`: `Fire_A` (1 orb shot)
- `AM_SG_Super_Combo`: `Attack_A_Dusk` → `Attack_B_Dusk` → `Attack_C_Dusk` (3 hits)

None of these clips carries notifies of its own, and none has root motion enabled. **Siege `Fire_*` are additive** (`AAT_LocalSpaceBase`, reference pose `Siege/Idle`); every other attack clip listed here is full-body. The minions have no `muzzle` bones; shots start from `gun_slide`.

Projectile VFX (since M5): `Mixed_Magic_VFX_Pack/VFX/NS_Dark_Solo_Projectile` (orb) and `NS_Dark_Solo_Impact` (hit / deflect burst), used by `/Game/_SG/Combat/Projectiles/BP_SGProjectile_Orb`.

### Environment
- **ModularSciFiStation:** 147 static meshes (walls, floors, doors, props), example map `/Game/ModularSciFiStation/Level/SciFiStationExampleMap`. The greybox corridor comes from this kit (M1).
- **SF_Shrine_V5:** 10 shrine props, map `/Game/SF_Shrine_V5/Maps/Overview`. Boss-room and temple dressing.
- **Scrapopolis:** 40 static meshes, 1 Niagara, maps `Level_Scrapopolis_Demo` / `_overview`.
- **LevelPrototyping:** 13 greybox meshes. Fallback blockout.

### VFX
- **SplineEffect2 (shadow tether):** `NS_Spline` … `NS_Spline18` plus `BP_SplineEffect` (`/Game/SplineEffect2/BP/`). The Blueprint drives a Niagara ribbon along a spline component, which we'll reuse for the stretching tether in M3. Demo map `L_SplineEffect`.
- **AbsorbtionFX:** `NS_Absorption_<Color>` in 10 colours (Black, Purple, Green… fit the shadow eruption).
- **Mixed_Magic_VFX_Pack:** 27 Niagara systems. Spells and Spirit Specials.
- **Vefects Stylized Fire:** 41 Niagara systems. Fire, candles, braziers.
- **RPGEnvironmentVFX:** 22 Niagara systems. Ambient glow, fireflies, crafting.
- **FXVarietyPack:** 21 Cascade systems plus 23 Blueprints. Impacts and hit sparks (legacy Cascade).

### Not usable / ignore
- `ModularSciFiStation/ThirdPersonBP/ThirdPersonOverview`: broken tutorial Blueprint (see load check).
- `ParagonRampage/.../M_Rock_To_Throw`: material fails to compile on SM6.
- Pack demo maps are for browsing only. Never build in them.
