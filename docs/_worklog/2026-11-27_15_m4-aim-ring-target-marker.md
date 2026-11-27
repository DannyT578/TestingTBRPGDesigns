# 2026-11-27 · 15 · M4 aim ring, target marker, solid shadow link

## Task
Owner feedback on worklog 14:
- **Wait** works.
- **Retry / Quit** work after losing in both rooms.
- The ground shadow is "almost good", but the **middle of the connecting shadow also gets the aura / writhing effect**. It should be **solid**.
- Add a **marker on the enemy you're selecting** when you hit Attack.
- **Push to GitHub.**
- **Start M4:** an aim ring widget with C++ grading, Perfect/Good/Miss multipliers in data, hitstop and camera shake. Done when changing a value in the data asset changes the ring.

## Result (builder-verified in PIE, with auto battle on)
- **Pushed** M0–M3 and the M3 polish to `origin/main`: 5 commits, 830 LFS objects, 139 MB.
- **Shadow link:** solid dark strip. The capture shows a plain dark streak between the hero's and beast's pools, with no wobble and no bands.
- **Aim ring:**
  - Room 03 with the default ring (0.9 s): three attacks, all **Good**. At the background editor's ~3 FPS, the auto release always lands on the same frame (1.000 s).
  - **Data-asset test:** the ring's `CloseSeconds` set to 6 s. The ring visibly closed over ~6 s around the Siege minion, with the "Hold Confirm – release when the rings meet" prompt (capture). Grades:
    - Perfect ×1.5 → 41 damage, message "PERFECT!   Hero hits Siege Minion for 41"
    - **Miss** ×0.5 → 14 damage (released at 6.333 s)
    - Perfect → the kill
  - All three multipliers work, and the data asset drives the ring. Then restored to 0.9 s.
- No LogSG warnings or errors. C++ built with no warnings.
- **Not verified by the builder** (needs real input or real frame rate):
  - The **target chevron**: it is only drawn during target choice, which auto battle skips.
  - **Hold/release** by hand.
  - **Cancel** back to target choice.
  - The **feel** of hitstop and shake (8 FPS hides it).
  - The grade pop-up's look.

## Changed
- **New C++ (`SG/Combat/`):**
  - `USGAimRingConfig` (data asset): ring steps, grade tunings, `ESGAimGrade`.
  - `USGAimRing`: rules and state machine.
  - `SGImpactFeedback`: hitstop and shake.
- **`USGBattleSubsystem`:**
  - Now a `UTickableWorldSubsystem`.
  - New `TurnState::Aiming`, plus `BeginHeroAttack`, `TickAim`, `ResolveAim`, `PushAimView`, `HandleConfirmReleased`.
  - Cancel before the press goes back to target choice.
  - Hit messages are prefixed with the grade.
  - `ExecuteAttack` takes an aim multiplier and grade.
  - The HUD gets the target actor.
- **`USGAttackAbility`:**
  - Reads `EventMagnitude` / `AimGrade.*` from the trigger.
  - `damage × crit × aim`.
  - Plays hitstop and shake at impact.
- **`USGBattleHUD`:** `NativeTick` projects the target to the screen. `NativePaint` draws the chevron, the rings with Perfect/Good guide bands, and the grade pop-up.
- **`USGBattleCameraSwayModifier::AddImpactShake`:** a decaying fast wobble on top of the sway.
- **`ASGCombatUnit`:** `GetAimRingConfig()` and `GetStrikingActors()`. The hero overrides both and adds its beast.
- **`ASGPlayerController`:** binds `IA_Confirm` `Completed`, which is the release.
- **Gameplay tags:** `AimGrade.Perfect/Good/Miss`.
- **Settings:** `DebugAutoAimJitterSeconds`.
- **Content:**
  - `/Game/_SG/Data/AimRing/DA_SG_AimRing_Basic`.
  - `BP_SGHero.AimRing`.
  - `M_SG_ShadowLink`'s HLSL is now a solid strip with soft sides and tapered ends.
- **Docs:**
  - New: [Aim Ring](../systems/Aim_Ring.md) and decision [0007](../decisions/0007-aim-ring-before-ability.md).
  - Updated: Battle_Flow, Beast, ARCHITECTURE, README, GLOSSARY.

## Design decisions
- **The ring runs before the ability** (decision 0007). The ability stays shared with enemies, and the result rides on the event payload.
- **Linear closing.** The gap between the rings reads directly as "how early you are". Time windows are converted to radius bands for the guide rings.
- **Worst-ring grade, average multiplier** for ring sequences. A combo is only Perfect if every ring was.
- **Miss still hits (×0.5).** A fumbled input shouldn't waste the turn. This is a tunable, so it can be set to 0.
- **Hitstop by per-actor `CustomTimeDilation`,** not global time dilation. The HUD, timers and camera keep running, so it reads as weight, not lag.
- **Shake in our camera modifier,** not a `UCameraShakeBase` asset. The engine's shake patterns live in the EngineCameras plugin, and one decaying wobble didn't justify the dependency.
- **The HUD draws with Slate lines (`NativePaint`),** so no textures or WBP are needed for the greybox. A WBP subclass can restyle it from `FSGAimRingView`.

## UE concepts used
- `UTickableWorldSubsystem`
- `UDataAsset`
- `FGameplayEventData` (`EventMagnitude`, `InstigatorTags`)
- Enhanced Input trigger events (`Started` / `Completed`, Pressed + Released triggers)
- `UUserWidget::NativePaint` / `FSlateDrawElement::MakeLines` / `MakeText`
- `UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition`
- `AActor::CustomTimeDilation`
- `UCameraModifier`

## Mistakes fixed
- **The first PIE run had no ring.** The hero's new `AimRing` was set on the Blueprint's default object, but PIE spawned with `None` until the Blueprint was **compiled**. Rule: after setting a newly added C++ property on a BP default object through tooling, compile the BP before PIE.
- **Long bash heredocs with quotes failed** in this shell. I switched to the Edit tool and script files.

## Placeholders
- Greybox ring and chevron: lines only, no textures, no sound. A styled WBP comes with the UI pass.

## Known issues / next steps
- **Owner playtest:**
  - The chevron moves with Left/Right.
  - Hold/release feels right at 0.9 s.
  - Cancel before the press returns to target choice.
  - Hitstop and shake strength.
  - Ring size (`InnerRadius` 70) at full screen.
- **M5 parry** is next.

## Source control
Pushed M0–M3 and polish to GitHub (`3f8c2b1`). This work is committed as one M4 commit (see below), not pushed.
