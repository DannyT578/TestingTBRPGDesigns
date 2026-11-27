# 2026-11-27 · 14 · M3 polish: shadow link, hero gesture, Wait action

## Task
Owner playtest feedback on M3:
- The rise and sink look decent. Keep them.
- Replace the spline tether with a **shadow on the floor**: the same aura look as the ground pools, like a long shadow from the hero to the beast's shadow.
- The hero should **not move**, but should play an animation that **motions the beast to attack**.
- Add a **skip-turn** option. Attack-only play always wins, so defeat and Retry couldn't be tested.

Also: committed M0–M3 (owner asked for it). See "Source control" below.

## Result (builder-verified in PIE, with Auto Battle on)
- **Shadow link:** a long dark streak runs on the floor from the hero's feet into the beast's pool. It has the pool's writhing edge and fades in with the pools. The spline cord and its Niagara FX are gone. Seen in captures of room 03 and room 05.
- **Hero:** stays on its spot during the attack (no lunge). The gesture is wired, but it's hard to see at the 8 FPS of a background editor. **The owner should eyeball it.**
- **Battles:**
  - Room 03 (1 Siege) won in round 4, then back to exploration.
  - Room 05 (3 minions, Lv2) was **lost in round 9** with auto-attack only. That's RNG variance (the M3 run won in round 9). The defeat path ran: "Battle LOST (round 9)".
- No LogSG warnings or errors. C++ built with no warnings (two builds).
- **Not verified by the builder:**
  - **Wait** and **Retry battle** both need menu input, which simulated key presses can't send to PIE.
  - The link mid-leap. The capture timing at 8 FPS missed the leap.

## Changed
- **C++:**
  - `SGBattleSubsystem.cpp`:
    - New **Wait** action (last menu entry) and `IsActionAvailable()`.
    - Wait sets the turn state to `Acting` (blocks input), shows "Hero waits", and ends the turn after `EnemyThinkSeconds`.
  - `SGHeroCharacter`:
    - With a beast, `BeginAttackPresentation` no longer lunges. It plays `CommandBeastAnim` as a dynamic montage in `CommandBeastSlot` (DefaultSlot), with root motion ignored, then calls `JoinAttack`.
    - New properties `CommandBeastAnim`, `CommandBeastSlot`, `CommandBeastPlayRate`.
  - `SGBeastActor`:
    - Removed `TetherSpline`, `TetherFX`, the spline-mesh pieces and all `Tether*` properties.
    - Added the `ShadowLink` decal plus `ShadowLinkMaterial`, `ShadowLinkWidth` and `ShadowLinkOverlap`, and `UpdateShadowLink()`.
- **Content:**
  - New `/Game/_SG/VFX/Beast/M_SG_ShadowLink`, duplicated from `M_SG_ShadowPool` with new HLSL.
  - Deleted `M_SG_ShadowTether` (no referencers left).
  - `BP_SGBeast_Rougarou.ShadowLinkMaterial` is set.
  - `BP_SGHero.CommandBeastAnim = MM_Attack_01`, play rate 0.9.
- **Docs:** Beast, Battle_Flow, ARCHITECTURE, README, GLOSSARY, ASSET_INVENTORY.
- **Settings:** `bDebugAutoBattle` was set to True for the test and back to False.

## Design decisions
- **The link is a decal, not a mesh or particles.** Decals sit *on* the floor, so the link is a shadow, not an object. It also reuses the pool's look (same HLSL style) for free.
  - Orientation: X down (the projection axis), Y along the link, so the material's `UV.x` runs pool to pool.
  - The beast end stays on the floor under the beast, so the shadow stretches during the leap.
- **Gesture via a dynamic montage in `DefaultSlot`,** not a new Anim Blueprint. The template `ABP_Unarmed` already has the slot, and `PlaySlotAnimationAsDynamicMontage` needs no montage asset.
- **Root motion is ignored** (`SetRootMotionMode(IgnoreRootMotion)`). `MM_Attack_01` has root motion enabled and would otherwise slide the hero forward. The hero doesn't use root motion anywhere else.
- **Wait uses a timer, not an ability.** Nothing happens to the ASC, so no GAS ability was added. When "Defend" or similar comes, it would become a real ability.

## UE concepts used
`UDecalComponent` orientation and scale, `SortOrder`, `FRotationMatrix::MakeFromXY`, `UAnimInstance::PlaySlotAnimationAsDynamicMontage`, root motion modes, Anim Blueprint slots.

## Mistakes fixed
- The first build failed with "Unable to build while Live Coding is active". A stale bare-editor process from the night before held Live Coding. I closed it gracefully, then built.
- I skipped a planned "turn the hero toward the target" step. It would have left the hero turned after the attack.

## Placeholders
- **The gesture is `MM_Attack_01`** (a punch, in place). No command or point animation exists in the packs. The Free Animation Library's `anim_PushButton_R` uses that pack's own skeleton copy, so it would need retargeting first.
- **The link is short at rest,** because the beast stands about 2.3 m from the hero, so it mostly merges with the pools. `HomeOffset` controls this.

## Known issues / next steps
- Owner playtest:
  - **Wait** works.
  - **Retry** re-summons the beast.
  - The gesture reads OK.
  - The link reads OK mid-leap.
- Possibly: a real "command" animation; a longer link at rest.
- Next milestone: **M4 aim ring**.

## Source control
Committed M0–M3 as four commits (project setup, C++, content, docs) on `main`. Not pushed.
