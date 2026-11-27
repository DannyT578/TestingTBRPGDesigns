# 2026-11-27 · 16 · M5 parry system: reaction windows, Perfect Defense, beast cover

## Task
Owner: M4 "looks great", start **M5**:
- `USGReactionWindowNotifyState`
- Parry input
- Damage negation
- A multi-hit enemy combo
- Perfect Defense double turn
- Spirit gain
- A beast cover animation (placeholder)

Done when: "you can resize a parry window on a montage timeline and feel the difference in PIE".

## Result (builder-verified in PIE, with auto battle on)
- **Room 03** (1 Siege, 3-hit `AM_SG_Siege_Combo`, auto-parry 75%):
  - All three windows opened and closed in order. Each was parried ("negated", +10 Spirit).
  - "3/3 hits defended → PERFECT DEFENSE" (+20 Spirit).
  - The next round logged "Perfect Defense consumed: hero gets 1 extra action(s)", and the hero attacked **twice in a row**. This happened in rounds 1 and 2.
  - Won in round 3.
- **Room 05** (Melee 2-hit, Ranged 1-hit, Super 3-hit; auto-parry 40%):
  - Unparried hits landed with scaled damage (Super hits of 6–10 instead of one ~18 hit).
  - Partial defenses ("1/3", "2/3") gave no bonus.
  - The Ranged single shot gave a Perfect Defense on one parry.
  - Spirit stopped at 100 (no "+Spirit" once full).
  - Won in round 11, then back to exploration.
- No LogSG warnings or errors. C++ built with **no warnings**.
- **Not verified by the builder** (need real input, real frame rate or eyes):
  - **Pressing F / RB by hand,** including the "Too early" lockout.
  - **Resizing a window and feeling it** (the milestone's done-when). The windows are in place and data-driven, but the feel is the owner's call.
  - The **beast stepping in front** and the KnockBack block.
  - The **diamond cue** and the PARRY! / PERFECT DEFENSE! pop-ups.
  - Whether the montage segment joins look acceptable.

## Changed
- **New C++:**
  - `SG/Combat/SGReactionWindowNotifyState`
  - `SG/Combat/SGReactionHandler` (base + `USGParryHandler`, plus the `FSGHitFeel` / `FSGReactionWindow` / `FSGHitOutcome` / `FSGReactionNotice` structs)
  - `SG/Combat/SGReactionComponent`
  - `SG/Abilities/SGSpiritGainEffect`
  - `SG/Editor/SGBuildCombatContentCommandlet`
- **`USGClipAnimInstance`:** a montage slot (`DefaultSlot`), registered and weighted the way `FAnimNode_Slot` does it. Root motion is set to ignore.
- **`USGAttackAbility`:** a montage path (`PlayMontageAndWait` + `WaitGameplayEvent(Event.Reaction)`). Damage moved into `ApplyHit(DamageScale)`, and hits on a dead target are skipped.
- **`ASGCombatUnit::GetAttackMontage()`** (the enemy returns `Definition->AttackMontage`). **`USGEnemyDefinition.AttackMontage`.**
- **`ASGHeroCharacter`:**
  - New `Reactions` component.
  - The beast covers on a parry.
  - `ResetToStartingStats` clears Perfect Defense.
- **`ASGBeastActor`:** `CoverBlock`, `EndCover`, `CoverAnimation` and the cover tuning.
- **`ASGPlayerController.ReactionInputs`** (input action → reaction tag), bound with `BindActionValueLambda` on `Started`.
- **`USGBattleSubsystem`:**
  - `HandleReaction` (enemy turns only).
  - Reaction notices go to the message line and a HUD pop-up.
  - Window cue.
  - Spirit changes refresh the HUD.
  - Perfect Defense → `HeroBonusActions` (the hero is re-queued in `EndTurn`). Turn bar shows `x2`.
  - "X attacks! Parry: F / RB" message.
- **`USGBattleHUD`:** `ShowPopup(label, colour, actor)` and `SetReactionCue(actor)` (a snapping diamond).
- **`SGImpactFeedback::Play`:** a raw-values overload.
- **Tags:** `Reaction`, `Reaction.Parry`, `Event.Reaction(.WindowOpen/.WindowClose)`, `Data.SpiritGain`, `State.PerfectDefense`.
- **Settings:** `DebugAutoReactChance` (0.75) and `bShowReactionWindows` (on).
- **Build.cs:** editor-only `UnrealEd`, `AnimationBlueprintLibrary`, `AssetRegistry`.
- **Content:**
  - New: `IA_Parry` (F + Gamepad_RightShoulder in `IMC_SG_Battle`), and `/Game/_SG/Enemies/Montages/AM_SG_Siege_Combo`, `AM_SG_Melee_Combo`, `AM_SG_Ranged_Shot`, `AM_SG_Super_Combo`.
  - `DA_Enemy_*.AttackMontage` set on all four definitions.
  - `BP_SGPlayerController.ReactionInputs` and `BP_SGBeast_Rougarou.CoverAnimation = KnockBack` (Blueprints compiled).
- **Docs:**
  - New: [Parry and Reactions](../systems/Parry_and_Reactions.md) and decision [0008](../decisions/0008-reaction-windows-on-montages.md).
  - Updated: Battle_Flow, Beast, ARCHITECTURE, README, GLOSSARY, GAS_Guide, ASSET_INVENTORY.

## Design decisions
See decision 0008. In short:
- **The hit lands at the window's close,** so one notify per hit.
- **Notify → GameplayEvent → ability → defender's component → handler by tag.**
- **A slot in the clip player** instead of per-skeleton Anim Blueprints.
- **Rewards play at contact, not at the press.** The deflected blow is the moment that should feel sharp.
- **Mistimed press = 0.35 s lockout,** so mashing loses (E33 does the same).
- **Perfect Defense = 1 extra action** (owner answer A5: no counterattack). Not stackable.
- **Parry is its own button** (F / RB), not Confirm, so "attack" and "defend" stay distinct and the Bible's "parry button" exists for a dodge to sit beside.

## UE concepts used
- `UAnimNotifyState` (`NotifyBegin` / `NotifyEnd`, `GetNotifyName`)
- `UAnimMontage` segments, slots and composite sections
- `FAnimInstanceProxy` slot API (`RegisterSlotNodeWithAnimInstance`, `GetSlotWeight`, `UpdateSlotNodeWeight`, `SlotEvaluatePose`) and why montage notifies need slot relevancy
- `UAbilityTask_PlayMontageAndWait`, `UAbilityTask_WaitGameplayEvent`
- `FGameplayEventData.OptionalObject`
- SetByCaller **modifier** GE (vs. the damage **execution**)
- Loose gameplay tags as battle state
- `EditInlineNew` / `DefaultToInstanced` / `Instanced` subobjects
- `UCommandlet`
- `UAnimPoseExtensions` (sampling poses)
- `BindActionValueLambda`

## Mistakes fixed
- **The editor-close command was blocked** by the auto-mode safety check. The owner closed it by hand.
- **The first build failed:** `SGHeroCharacter.cpp` called `SetLooseGameplayTagCount` without including `AbilitySystemComponent.h`.
- **The first impact estimate picked finger, twist and debris bones** ("frag022", "ring_03_l"). Those are now excluded, and the estimates moved to weapon and hand bones.
- **A long bash heredoc failed again.** Edit scripts go into the scratchpad as `.py` files.

## Placeholders
- **Beast cover = Rampage `KnockBack`** played in front of the hero. A real parry/cover animation is on the animation side track.
- **Combos = Paragon single-attack clips strung together** (the joins pop). Window positions are auto-estimated first drafts.
- **No parry sound** (the Bible wants a sound placeholder per hit; still none in the project).

## Known issues / next steps
- **Owner playtest:**
  - Parry by hand on all four enemies.
  - Resize a window in `AM_SG_Siege_Combo` and feel it.
  - The Too-early lockout.
  - The beast cover.
  - `x2` turns.
- `AM_SG_Ranged_Shot`'s window starts at 0 s (impact estimate 0.18 s). It probably needs moving by hand.
- The first commandlet run logged 5 warnings while creating packages; I didn't capture them, and a second run was clean.
- M5 is complete pending the playtest. **Next: M6** skills + progression.

## Source control
Not committed yet. Suggested commit, once the owner has playtested:
`M5: parry reaction windows, Perfect Defense double turn, Spirit gain, beast cover`
