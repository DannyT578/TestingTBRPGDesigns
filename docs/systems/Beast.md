# System: Beast (the Rougarou)

> **Status: M3 complete** (2026-11-26), polished 2026-11-27 (the spline tether became a ground shadow link; the hero now gestures instead of lunging). Summon, dismiss, shadow blend, shadow pools, shadow link, leap attack and hit reactions exist and were tested in PIE. Verified against the source on 2026-11-27. Related: [Battle Flow](Battle_Flow.md) · [ARCHITECTURE](../ARCHITECTURE.md) · decision [0006](../decisions/0006-clip-anim-instance.md)

## Purpose
The hero's spirit beast. It rises out of the hero's shadow when a battle starts, stays linked to the hero by a long shadow on the floor, joins the hero's attacks, flinches when the hero is hit, and sinks back into the shadow when the battle ends or the hero falls.

**The Bible's core rule:** hero and beast are **one combat unit**. The beast is a plain actor with **no AbilitySystemComponent, no stats and no turn**. Everything in this system is presentation, driven by the hero.

## Where it lives

| Piece | Kind | Path |
| --- | --- | --- |
| `ASGBeastActor` | C++ actor: states, rise/sink, shadow link, leap, reactions | `SG/Beasts/SGBeastActor.h/.cpp` |
| `USGClipAnimInstance` | C++ anim instance: plays one clip + layers additive clips | `SG/Animation/SGClipAnimInstance.h/.cpp` |
| `BP_SGBeast_Rougarou` | The beast (Rampage mesh at 0.85 scale, clips, materials, tuning) | `/Game/_SG/Beasts/Rougarou/` |
| `M_SG_BeastShadowOverlay` | Overlay material: darkens the body below a world height | `/Game/_SG/VFX/Beast/` |
| `M_SG_ShadowPool` | Deferred decal: dark pool with a writhing edge | `/Game/_SG/VFX/Beast/` |
| `M_SG_ShadowLink` | Deferred decal: a **solid** dark strip with soft sides and tapered ends (owner: no aura in the link, 2026-11-27) | `/Game/_SG/VFX/Beast/` |
| Hero hook-up | `BP_SGHero` → Beast → `BeastClass`, `CommandBeastAnim` | `SG/Characters/SGHeroCharacter.h/.cpp` |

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
- **Shadow link:** a third decal (`ShadowLink`) flat on the floor from the hero's feet to the point under the beast, re-placed every frame.
  - It reads as the hero's own shadow reaching out to the beast's. It fades in with the pools and stretches when the beast leaps (its beast end stays on the floor under the beast).
  - Its length is the distance plus `ShadowLinkOverlap` at each end, so it runs into both pools. It sorts under the pools (`SortOrder` −1).
  - Orientation: a decal projects along its X axis, so X points down and Y points along the link. The material's `UV.x` then runs pool to pool.
  - Replaced (2026-11-27, owner feedback) a spline tether through the air: spline-mesh body plus Dynamic Spline FX 2. It read as a cord, not a shadow.
- **Joining attacks:** the hero's `BeginAttackPresentation` asks the beast to `JoinAttack`. With the beast out, the hero **stays on its spot** and plays `CommandBeastAnim` (a "go!" gesture in the Anim Blueprint's `DefaultSlot`, root motion ignored) instead of lunging. The beast:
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
| Shadow Link | `ShadowLinkMaterial` `M_SG_ShadowLink`, `ShadowLinkWidth` 110, `ShadowLinkOverlap` 60 |
| Components | `Mesh` (mesh, scale, rotation −90 yaw) |
| On `BP_SGHero` | `CommandBeastAnim` `MM_Attack_01` (placeholder), `CommandBeastSlot` `DefaultSlot`, `CommandBeastPlayRate` 0.9 |

Material looks (colours, ripple speed) are parameters and HLSL inside the three `M_SG_*` materials.

## Extending it
- **Another beast:** a new Blueprint subclass of `ASGBeastActor` with its own mesh and clips, set as the hero's `BeastClass`. The shadow materials work on any mesh.
- **Beast Skills (M6):** add methods like `JoinAttack` (for example `CoverHero` for the parry step-in) and call them from the skill abilities' presentation hooks.
- **Parry cover (built in M5):** `CoverBlock(Attacker)` steps the beast `CoverDistance` in front of the hero toward the attacker (`CoverStepSeconds`) and plays `CoverAnimation` (placeholder: Rampage `KnockBack`) on every parried hit. `EndCover()` walks it home when the attack ends. The hero calls both from its reaction component's notices. See [Parry and Reactions](Parry_and_Reactions.md).
- **Real animations:** the leap-over and cover animations are on the animation side track. When they exist, swap the clips here.

## Gotchas
- **Rampage's (and the minions') hit reactions are additive animations.** Single-node playback (`PlayAnimation`) can't play them (it logs "Setting an additive animation … is not allowed"). That's why battle units use `USGClipAnimInstance` ([0006](../decisions/0006-clip-anim-instance.md)).
- The beast's properties are `EditDefaultsOnly`. Tune them on the Blueprint, not on a spawned instance.
- On the bright greybox stage the pools are subtle (soft and stretched at the camera's low angle). They will read better on darker stage art.
- The leap is code-driven movement plus the attack clip, not a real leap-over animation yet (placeholder).
- **The hero's gesture is a placeholder** (Manny's `MM_Attack_01`, a punch). No "command" animation exists in the packs. The Free Animation Library's `anim_PushButton_R` was considered, but it uses that pack's own copy of the mannequin skeleton, so it can't play on the template Manny without retargeting.
- At rest the beast stands close to the hero, so the link is short and mostly merges with the two pools. It reads clearly when the beast leaps. Push `HomeOffset` out to make it longer at rest.
