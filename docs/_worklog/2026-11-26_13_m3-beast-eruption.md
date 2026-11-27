# 2026-11-26 · 13 · Beast eruption (M3)

## Task
M3 from the Bible:
- Rampage as `ASGBeastActor`.
- Summon and dismiss sequences.
- Shadow blend (dissolve material, decal, Niagara).
- Shadow tether with Dynamic Spline FX 2.
- Beast hit reactions.

Done when: "the beast rises from the shadow at battle start, stays tethered, and sinks back at the end".

## Result (builder-verified in PIE, with Auto Battle on)
- **Summon** (summon time temporarily raised to 8 s to capture it):
  - The screen reveals and "The Rougarou rises from your shadow!" shows.
  - Pools spread first, then a pure-shadow silhouette climbs out of the floor and solidifies from the head down. The legs stay melted into the shadow.
  - The dark eruption burst plays, and the tether arcs from the hero's feet to the beast.
  - The first round starts after the rise (log: `Beast … summoned (1.40s)`, then `Round 1` 1.4 s later at normal speed).
- **Leap attack** (leap and return temporarily 2.5 s each):
  - On the hero's turn the beast leaps in an arc over and past the hero toward the target, and the tether stretches up behind it.
  - It strikes, hops back, and the damage lands at its impact.
- **Hit reaction:** when an enemy hits the hero, Rampage flinches (additive layer over its idle).
- **Victory:**
  - Room 03 (1 Siege) won in round 4.
  - Room 05 ambush (3 minions, Lv2) won in round 9.
  - Both times the beast sank before the cover transition and the player was back in exploration.
- **Defeat** (hero HP temporarily set to 30): "Battle LOST (round 2)". The beast sank and ended hidden (`bHidden = true` checked on the PIE actor).
- **Additive warnings fixed:** 0 "additive animation" warnings in the final run (there were dozens before, see below). Minion deaths, idles and hit reactions look right in the screenshot.
- No LogSG warnings or errors. C++ built with no warnings.
- **Not verified by the builder:**
  - **Retry battle re-summoning the beast.** The code path is `HideBeast` then `BeginFight` then `SummonBeast`, the same path as a fresh battle, but Retry needs menu input, which simulated key presses can't send.
  - How it looks on the boss stage.

## Changed
- **New C++:**
  - `SG/Beasts/SGBeastActor.h/.cpp`
  - `SG/Animation/SGClipAnimInstance.h/.cpp`
- **Modified C++:**
  - `SGHeroCharacter`:
    - `BeastClass`; spawns and binds the beast in BeginPlay, destroys it in EndPlay.
    - `GetBeast()`.
    - Forwards `BeginAttackPresentation` (beast `JoinAttack`), `PlayHitReaction` and `PlayDeath` (beast `Dismiss`).
  - `SGBattleSubsystem`:
    - `SummonBeast` (between Reveal and the first round) and `HideBeast` (return, retry, abort).
    - The victory hold waits for the dismiss.
  - `SGEnemyUnit`: plays clips through `USGClipAnimInstance` (additive clips layer). Death holds the last frame.
- **Build.cs:** added `Niagara`.
- **Content:**
  - `/Game/_SG/Beasts/Rougarou/BP_SGBeast_Rougarou`
  - `/Game/_SG/VFX/Beast/M_SG_BeastShadowOverlay`, `M_SG_ShadowPool`, `M_SG_ShadowTether`
  - `BP_SGHero.BeastClass`
- **Settings:** `bDebugAutoBattle` was set to True for testing and back to False.

## Design decisions
- **The beast is an `AActor` the hero owns,** not a combat unit (the Bible: one ASC per unit). The hero forwards events to it, so the abilities and the battle flow never talk to the beast directly, except for summon and dismiss, which are battle-flow moments.
- **Shadow blend via an overlay material**, not a dissolve in the beast's own materials. The overlay works on any mesh without editing pack materials. It is world-height based, so "below the line = shadow".
- **Rise by sinking the mesh under the floor.** The stage floor hides the hidden part for free; the overlay softens the cut. Rejected: a clip-plane dissolve (needs edits to the pack materials, or masked materials).
- **The tether is my own spline-mesh body plus the pack's Niagara on the same spline.** The pack's systems are additive glows, which can't look *dark* on their own; the dark body gives it shadow, and the pack FX gives it energy. The arc grows with distance, so stretching is visible.
- **The beast's timing drives the hero's attack timing** (the hit lands with the claws). Rejected: two independent timelines (the damage number would pop before the beast arrives).
- **Native clip anim instance ([0006](../decisions/0006-clip-anim-instance.md))** for additive hit reactions, instead of hand-built Anim Blueprints per skeleton.
- **Home spot to the hero's left and slightly forward.** The first try (behind-left) put Rampage right in front of the battle camera, half off-screen.

## UE concepts used
`UAnimInstance` + `FAnimInstanceProxy` (`PreUpdate` / `Update` / `Evaluate`, worker-thread animation), additive animation (`FAnimationRuntime::AccumulateAdditivePose`), overlay materials (`SetOverlayMaterial`), translucent unlit materials, deferred decals (`UDecalComponent`), `USplineComponent` + `USplineMeshComponent`, Niagara Spline data interface (reads the attach-parent spline), `UNiagaraFunctionLibrary::SpawnSystemAtLocation`, Material Instance Dynamic parameters animated from C++, absolute-transform components.

## Mistakes fixed
- Material Custom-node inputs couldn't be set in one go through the MCP property tool ("insertion points are ambiguous"). The fix: set one input, read the array back, and append copies of that element.
- The first beast placement was off-camera (see above).
- Timing tweaks for screenshots (8 s summon, 2.5 s leap) and the 30 HP test hero were all restored, and checked after saving.

## Placeholders
- Rampage model and clips. The leap is code-driven movement plus `Attack_Melee_A`, not a real leap-over animation. There is no parry cover animation (M5).
- Tether and pool looks are greybox shaders, tuned on a white stage.

## Known issues / next steps
- Owner playtest, including Retry (re-summon) and how the beast reads on the boss stage.
- M5 needs montages and AnimNotifyStates for reaction windows, so expect Anim Blueprints for the parry enemies then.
- Next milestone: **M4 aim ring**.
