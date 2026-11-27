# 0007 · The aim ring runs before the attack ability and hands it the result

**Date:** 2026-11-27 · **Status:** accepted · Systems: [Aim Ring](../systems/Aim_Ring.md), [Battle Flow](../systems/Battle_Flow.md)

## Context
Bible: every player attack has an aim ring. Hold the button, the outer ring closes, release on time. The grade (Perfect / Good / Miss) scales damage. M2's `USGAttackAbility` is shared by **every** unit: the hero and all enemies attack through the same ability, triggered by `Event.Action.Attack`.

Where should the ring live?

## Options considered
1. **Inside the ability:** an AbilityTask that shows the ring, waits for input, then continues to the impact. This is the "pure GAS" route. But the ability would need UI and input access, and enemies would need a "skip the ring" branch.
2. **During the attack (Lost Odyssey style):** the ring closes while the beast leaps, and the release lands the hit. The best feel, but the ring's timing would be tied to animation timing (leap length, impact frame), and the two would need tuning together.
3. **Before the ability:** the battle flow runs the ring after the target confirm. It then sends the attack event with the result in the payload (`EventMagnitude` = multiplier, `InstigatorTags` = `AimGrade.*`).

## Decision
Option 3.

## Why
- **The ability stays unit-agnostic.** Enemies send the same event without a grade and hit at ×1. No branches.
- **Input already lives in the battle flow** (menu, target choice), so the ring is one more `TurnState` (`Aiming`), not a second input path.
- **Event payloads are how GAS hands an ability its inputs.** Target and grade travel together, and the ability reads them like any other trigger data.
- **The ring's rules are a plain UObject (`USGAimRing`),** so the debug auto-battle can play the ring with the same rules as a human, and the logic can be tested without UI.
- **Timing is tuned in one data asset,** with no coupling to animation lengths.

## Consequences
- The ring finishes before the beast moves, so the hit lands ~1.5 s after the release (leap + strike). The grade pop-up and the hitstop and shake at impact link the two.
- Ring sequences (combos) work the same way: all rings first, then one attack with the averaged multiplier. Multi-hit attacks with a ring per hit would need option 2 or an AbilityTask later.

## Revisit when
- Playtests say the release should *be* the hit (option 2 feel). The ring logic (`USGAimRing`) can move into an AbilityTask without changes. Only the trigger point moves.
- M6 skills want a ring per hit inside one ability.
