# 0008 · Reaction windows: notify → GameplayEvent → defender's handlers; the hit lands at window close

**Date:** 2026-11-27 · **Status:** accepted · Systems: [Parry and Reactions](../systems/Parry_and_Reactions.md), [Battle Flow](../systems/Battle_Flow.md)

## Context
Bible (M5): enemy hits carry reaction windows authored as AnimNotifyStates, so a designer can drag and resize them on a timeline. Pressing Parry inside a window negates the hit. A new reaction type must be addable as "a tag + a handler class", with no edits to existing handlers.

Until now an enemy attack was one clip with one timed hit (`AttackImpactSeconds`), played by `USGClipAnimInstance`, which had no montage support.

## Options considered
1. **Notify calls the battle subsystem directly.** Simple, but it ties an animation asset class to the battle rules, and the montage editor preview would need guarding.
2. **Notify → GameplayEvent to the attacker's ASC; the attack ability forwards to the target's reaction component** (chosen).
3. **Two notifies per hit:** a window state plus a separate "Hit" notify. More flexible (a window can end after the impact), but twice the authoring, and the two can drift apart.
4. **An Anim Blueprint per minion skeleton with a Slot node** instead of extending the clip player. That's the textbook route, but it needs a new asset per skeleton that the MCP tools can't author, and it gives up decision 0006's "no per-skeleton ABP" setup.

## Decision
- **Option 2, with the hit landing at the window's close (one notify per hit).**
- **The clip player gets a montage slot** (instead of option 4).
- **Handlers are instanced UObjects on a `USGReactionComponent`,** one per `Reaction.*` tag.

## Why
- **GameplayEvents are the GAS idiom** for "something in an animation happened" (`WaitGameplayEvent`). The ability already owns the attacker → target relationship, so it is the natural router.
- **One notify per hit** keeps "when it hits" and "when you may parry" in one place. Dragging the window *is* tuning the hit.
- **Handlers keyed by tag** satisfy the extension rule. A dodge is `Reaction.Dodge` + `USGDodgeHandler` + an input entry. The component, notify and ability don't change, and each handler only sees its own windows.
- **The component lives on the defender,** so another unit (a parrying enemy, a second hero) can get reactions with its own tuning.
- **The slot in the clip player** is ~20 lines that mirror `FAnimNode_Slot`. Every minion gets montages without new assets.

## Consequences
- **A window can't extend past its impact.** E33-style "late parry" grace needs either option 3 or a `GraceAfterImpact` value on the notify.
- **The first-draft montages come from a commandlet** (`SGBuildCombatContent`), because the MCP tools can't create montages or notifies. After that they are hand-tuned assets.
- **Perfect Defense is a loose tag** owned by the battle flow, not a GameplayEffect. If M6 adds effects that react to it (e.g. "while Perfect Defense: +crit"), it may become a duration GE that grants the tag.
- **Units without a montage keep the old timed hit, which has no window.** Today that is only the hero's attack.

## Revisit when
- Playtests want a late-parry grace or hit timing separate from the window (→ option 3, or a grace value).
- Enemies get real Anim Blueprints (locomotion etc.) → drop the clip player's slot for the ABP's.
- Reactions need to be blocked by states (stun, silence) → check `ActivationBlockedTags`-style tags in `IsInputAccepted`.
