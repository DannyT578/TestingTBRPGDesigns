# System: Beast (the Rougarou)

> **Status: M3 complete** (2026-11-26). Summon, dismiss, shadow blend, shadow pools, tether, leap attack and hit reactions exist and were tested in PIE. Verified against the source on 2026-11-26. Related: [Battle Flow](Battle_Flow.md) · [ARCHITECTURE](../ARCHITECTURE.md) · decision [0006](../decisions/0006-clip-anim-instance.md)

## Purpose
The hero's spirit beast. It rises out of the hero's shadow when a battle starts, stays linked to the hero by a stretching shadow tether, joins the hero's attacks, flinches when the hero is hit, and sinks back into the shadow when the battle ends or the hero falls.

**The Bible's core rule:** hero and beast are **one combat unit**. The beast is a plain actor with **no AbilitySystemComponent, no stats and no turn**. Everything in this system is presentation, driven by the hero.

## Where it lives

| Piece | Kind | Path |
| --- | --- | --- |
| `ASGBeastActor` | C++ actor: states, rise/sink, tether, leap, reactions | `SG/Beasts/SGBeastActor.h/.cpp` |
| `USGClipAnimInstance` | C++ anim instance: plays one clip + layers additive clips | `SG/Animation/SGClipAnimInstance.h/.cpp` |
| `BP_SGBeast_Rougarou` | The beast (Rampage mesh at 0.85 scale, clips, materials, tuning) | `/Game/_SG/Beasts/Rougarou/` |
| `M_SG_BeastShadowOverlay` | Overlay material: darkens the body below a world height | `/Game/_SG/VFX/Beast/` |
| `M_SG_ShadowPool` | Deferred decal: dark pool with a writhing edge | `/Game/_SG/VFX/Beast/` |
| `M_SG_ShadowTether` | Translucent tether body with violet pulses | `/Game/_SG/VFX/Beast/` |
| Hero hook-up | `BP_SGHero` → Beast → `BeastClass` | `SG/Characters/SGHeroCharacter.h/.cpp` |

## How it connects

```mermaid
sequenceDiagram
    participant BS as USGBattleSubsystem
    participant H as ASGHeroCharacter
    participant B as ASGBeastActor
    Note over H,B: Hero BeginPlay spawns the beast (hidden) and binds it
    BS->>B: AnchorToHero + Summon (after the stage is revealed)
    B-->>BS: SummonSeconds, then the first round starts
    BS->>H: attack ability -> BeginAttackPresentation
    H->>B: JoinAttack(Target) -> leap, strike, leap back
    B-->>H: impact / total timing (the hit lands with the claws)
    BS->>H: hit -> PlayHitReaction
    H->>B: PlayHitReaction (additive flinch)
    alt victory
        BS->>B: Dismiss, then the cover transition
    else hero down
        H->>B: Dismiss (PlayDeath)
    end
    BS->>B: HideImmediately (return, retry, abort)
```

- **States:** `Hidden → Summoning → Present → Dismissing → Hidden`. The actor ticks only while it is visible.
- **Home spot:** `HomeOffset` from the hero's feet, in the hero's facing (default 40 cm forward, 250 cm left), anchored after the hero is placed on the stage.
- **Rising out of the shadow:**
  - The mesh starts `SinkDepth` below the floor (the floor hides it) and eases up over `SummonSeconds`.
  - The **overlay material** draws over the mesh's own (pack) materials and turns everything below `ShadowLineZ` into shadow. The line starts above the beast's head (pure silhouette) and settles `ShadowBlendHeight` above the feet, so the body solidifies top-down and the legs stay melted into the shadow.
  - Two **decal pools** (under the beast and under the hero) fade in first, so the shadow spreads before the beast climbs out.
  - An optional Niagara burst (`EruptionSystem`, currently `NS_Dark_Owner_Cast_Spell`) plays at the feet.
- **Tether:** a 3-point spline from the hero's feet to the beast's hips, re-shaped every frame.
  - Arc height = distance × `TetherArcPerDistance` (capped), so it arches higher as the beast moves away.
  - The body is 10 spline-mesh pieces (engine cylinder) with `M_SG_ShadowTether`, tapering from hero to beast.
  - `TetherFX` (Dynamic Spline FX 2 `NS_Spline8`) flows along the same spline. Its Spline data interface finds `TetherSpline` because the Niagara component is attached to it.
- **Joining attacks:** the hero's `BeginAttackPresentation` asks the beast to `JoinAttack`. The beast:
  1. leaps in an arc (`LeapHeight`) to `AttackStandoff` short of the target, over or past the hero;
  2. plays its attack clip;
  3. hops back to its home spot.

  The beast's timing replaces the hero's lunge timing: impact = `LeapSeconds` + `AttackAnimationImpactSeconds`.

## Data and tuning (all on `BP_SGBeast_Rougarou`)

| Group | Values (defaults) |
| --- | --- |
| Beast | `BeastName` "Rougarou", `HomeOffset` (40, −250, 0) |
| Animation | Idle `Idle`, summon `Ability_Enrage_Start`, attack `Attack_Melee_A` (impact 0.45 s), hit `HitReact_Front` (additive) |
| Summon | `SummonSeconds` 1.4, `DismissSeconds` 1.0, `SinkDepth` 320, `EruptionSystem` |
| Attack | `LeapSeconds` 0.35, `ReturnSeconds` 0.4, `LeapHeight` 180, `AttackStandoff` 200 |
| Shadow | `ShadowBlendHeight` 70, `ShadowFade` 90, `SilhouetteHeight` 330, pool radii 230 (beast) / 110 (hero) |
| Tether | 10 segments, width 10 → 26 cm, arc 0.18 × distance (max 220), end heights 5 / 60 cm |
| Components | `Mesh` (mesh, scale, rotation −90 yaw), `TetherFX` (Niagara asset) |

Material looks (colours, ripple speed) are parameters and HLSL inside the three `M_SG_*` materials.

## Extending it
- **Another beast:** a new Blueprint subclass of `ASGBeastActor` with its own mesh and clips, set as the hero's `BeastClass`. The shadow materials work on any mesh.
- **Beast Skills (M6):** add methods like `JoinAttack` (for example `CoverHero` for the parry step-in) and call them from the skill abilities' presentation hooks.
- **Parry cover (M5):** a `CoverHero()` that moves the beast between the hero and the attacker. The tether already follows wherever the beast goes.
- **Real animations:** the leap-over and cover animations are on the animation side track. When they exist, swap the clips here.

## Gotchas
- **Rampage's (and the minions') hit reactions are additive animations.** Single-node playback (`PlayAnimation`) can't play them (it logs "Setting an additive animation … is not allowed"). That's why battle units use `USGClipAnimInstance` ([0006](../decisions/0006-clip-anim-instance.md)).
- The beast's properties are `EditDefaultsOnly`. Tune them on the Blueprint, not on a spawned instance.
- On the bright greybox stage the pools are subtle (soft and stretched at the camera's low angle). They will read better on darker stage art.
- The leap is code-driven movement plus the attack clip, not a real leap-over animation yet (placeholder).
