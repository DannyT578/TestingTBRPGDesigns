# Aim Ring

**Purpose:** every hero attack needs an input, the Lost Odyssey-style aim ring. Pick a target, then:
- **Hold Confirm.** An outer ring closes in on an inner ring around the enemy.
- **Release** when the two rings meet.

The timing is graded **Perfect / Good / Miss**. The grade scales the damage and sets how hard the hit feels (hitstop plus camera shake).

Built in M4 (2026-11-27).

## Where it lives

| Piece | Where | Role |
| --- | --- | --- |
| `USGAimRingConfig` | `Source/.../SG/Combat/SGAimRingConfig.h` | **Data asset:** ring speeds, timing windows, and per-grade damage, hitstop, shake, label and colour |
| `DA_SG_AimRing_Basic` | `/Game/_SG/Data/AimRing/` | The slice's ring setup, assigned to `BP_SGHero.AimRing` |
| `USGAimRing` | `SG/Combat/SGAimRing.h` | **The rules:** a press/release/tick state machine and the grading formula. No UI, no input |
| `USGBattleSubsystem` | `SG/Battle/SGBattleSubsystem.cpp` (*Aim ring* section) | Runs a ring between the target confirm and the Attack ability. Feeds input in and the HUD out |
| `USGBattleHUD` | `SG/UI/SGBattleHUD.cpp` (`NativePaint`) | Draws the rings, the target chevron and the grade pop-up |
| `USGAttackAbility` | `SG/Abilities/SGAttackAbility.cpp` | Reads the result from the attack event: multiplies damage, plays the hit feel |
| `SGImpactFeedback` | `SG/Combat/SGImpactFeedback.h` | Hitstop (per-actor time dilation) and the camera shake call |
| `USGBattleCameraSwayModifier::AddImpactShake` | `SG/Battle/SGBattleCameraSwayModifier.cpp` | The shake itself: a fast, decaying wobble on top of the sway |

## How it connects

```mermaid
sequenceDiagram
    participant P as Player (Confirm)
    participant BS as USGBattleSubsystem
    participant R as USGAimRing
    participant H as USGBattleHUD
    participant A as USGAttackAbility
    P->>BS: Confirm on a target
    BS->>R: Start(hero's AimRing config)
    BS->>H: SetTargetActor + SetAimRing(view) every tick
    P->>BS: press (Started)
    BS->>R: Press(): outer ring starts closing
    P->>BS: release (Completed)
    BS->>R: Release(): graded
    BS->>H: grade pop-up
    Note over BS: wait ResultHoldSeconds
    BS->>A: Event.Action.Attack (EventMagnitude = multiplier, InstigatorTags = AimGrade.*)
    A->>A: damage x crit x aim, then hitstop + shake at impact
```

**The ring runs *before* the ability, not inside it.**
- The ability stays the same for every unit. Enemies send the same event with no grade, so they hit at multiplier 1 with no extra feel.
- Input stays in the battle flow, where the menu input already is.
- The result travels on the event, the GAS way to hand an ability its inputs.

## Grading
- Time is measured from the **press**.
- The rings meet at `CloseSeconds`.
- The grade uses `|release − CloseSeconds|`:
  - within `PerfectWindowSeconds` → **Perfect**
  - within `GoodWindowSeconds` → **Good**
  - otherwise → **Miss**
- Early and late count the same.
- Holding past the Good window misses automatically, so the ring never shrinks forever.
- The outer ring closes **linearly in time**, so the gap you see is exactly how early you are.
- The faint guide rings show the Perfect band (gold) and the Good band (teal), converted from seconds to radius.

**Ring sequences** (for later combos): list several `Rings` in the config.
- Each ring needs its own press and release, with a `StepGapSeconds` pause between them.
- The attack's **grade is the worst ring**, so a combo is only Perfect if every ring was.
- The **multiplier is the average** of the rings' multipliers.
- The slice uses one ring (owner answer, 2026-11-25).

## Tuning (all in `DA_SG_AimRing_Basic`)

| Value | Default | Effect |
| --- | --- | --- |
| `Rings[i].CloseSeconds` | 0.9 s | Ring speed. Lower = faster and harder |
| `Rings[i].StartScale` | 3.0 | How big the outer ring starts (× inner radius) |
| `Rings[i].PerfectWindowSeconds` | 0.07 s | ± window for Perfect |
| `Rings[i].GoodWindowSeconds` | 0.20 s | ± window for Good |
| `InnerRadius` | 70 | Inner ring size on screen (Slate units) |
| `StepGapSeconds` / `ResultHoldSeconds` | 0.2 / 0.35 s | Pause between rings / before the attack plays |
| `Perfect` | ×1.5, hitstop 0.09 s, shake 1.2° for 0.3 s | |
| `Good` | ×1.0, hitstop 0.04 s, shake 0.5° for 0.2 s | |
| `Miss` | ×0.5, no hitstop or shake | A fumble still hits, weakly |

The aim multiplier stacks with a critical hit: `damage × crit × aim`.

Debug: with Project Settings → Shadowbound Gulf Battle → `bDebugAutoBattle` on, the hero also plays its own ring. It presses at once and releases at `CloseSeconds ± DebugAutoAimJitterSeconds` (0.25 s), so test runs score a mix of grades under the real rules.

## Lifecycle
1. Hero turn → **Attack** → Left/Right moves the **gold chevron** between enemies → **Confirm**.
2. `TurnState = Aiming`. The ring appears around the chosen enemy and the message reads "Hold Confirm – release when the rings meet".
   - **Cancel** still goes back to target choice until you press.
3. **Press and hold:** the outer ring stops pulsing and closes.
4. **Release:** the grade pops up over the ring (PERFECT! / Good / Miss) and fades out over 0.9 s.
5. After `ResultHoldSeconds` the ring hides, and the hero gestures while the beast leaps.
6. **At impact:**
   - Damage is multiplied by the grade.
   - Beast, hero and victim freeze for the hitstop.
   - The camera jolts.
   - The message reads e.g. "PERFECT!   Hero hits Siege for 52".

## Extending it
- **A new attack with its own ring:**
  1. Make another `USGAimRingConfig` asset.
  2. For now, the ring comes from the unit (`GetAimRingConfig()`). When M6 adds skills, give each skill ability its own config property and pass it to `BeginHeroAttack`.
- **A different look:** the HUD only reads `FSGAimRingView`. A WBP subclass of `USGBattleHUD` (set in Project Settings → `BattleHUDClass`) can draw it with images and animations instead of lines.
- **Reaction windows (M5)** are a separate system: enemy-side timing on animation notifies, not this ring.

## Gotchas
- `ETriggerEvent::Completed` on `IA_Confirm` is the **release**. The action has two triggers, **Pressed + Released**:
  - **Press:** Pressed fires, so the action goes to *Triggered* and we get `Started`. That is the menu confirm or the ring press.
  - **While held:** Released keeps the action *Ongoing*, so no second `Started` and no `Completed`.
  - **Release:** *Triggered* for one frame, then *None*, which gives `Completed`.
  
  Removing the Released trigger would make `Completed` fire one frame after the press instead, and every ring would grade at once.
- Hitstop uses `CustomTimeDilation` on actors, so world timers keep running. The ability's recover timer isn't paused by the freeze, which makes the beast's return about 0.1 s "later" relative to the ability's end. That's invisible at these values.
- `APlayerCameraManager::FindCameraModifierByClass` matches the **exact** class. The shake looks up the class named in Project Settings, so a Blueprint subclass of the sway modifier still works.
- Simulated key presses don't reach PIE (see the builder notes), so the hold/release itself must be tested by hand. Auto battle exercises the same rules.
