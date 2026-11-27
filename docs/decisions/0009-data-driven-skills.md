# 0009 · Skills are data assets run by one ability class, one spec per learned skill

**Date:** 2026-11-27 · **Status:** accepted · Systems: [Skills, Progression and Accessories](../systems/Skills_and_Progression.md)

## Context
M6 needs Beast Skills in three branches (1–2 each), Spirit Specials with costs, and level-up unlocks. The Bible says actions are GameplayAbilities, costs are GameplayEffects, and data decides "what happens". The GAS guide sketched "one `GA_` per skill".

## Options considered
1. **One Blueprint `GA_` per skill with a Cost GE asset per price.** This is the textbook route: very flexible per skill, but there are many small assets, and every number is spread across several assets.
2. **One C++ ability class for every skill, driven by a `USGSkillDefinition` data asset** that rides on the ability **spec** (SourceObject). The cost is read from the definition through `CheckCost`/`ApplyCost` overrides. (Chosen.)
3. **Skills outside GAS:** the battle flow applies effects directly. Rejected: it gives up cost checks, tags and `showdebug`.

## Decision
Option 2. The hero grants `USGSkillAbility` once per learned skill (`FGameplayAbilitySpec(…, SourceObject = skill)`). The battle flow runs a chosen spec with `TriggerAbilityFromGameplayEvent(SpecHandle, …)`, and the payload carries the targets and the aim-ring result.

## Why
- **Every number about a skill lives in one asset** (cost, multiplier, turns, VFX), which is easy to tune and review.
- **Each learned skill is still a separate GAS spec:** it shows in `showdebug abilitysystem`, and GAS blocks it when Spirit is short.
- **Running a specific spec avoids a shared trigger tag,** which would fire every granted skill at once.
- **Turn-counted buffs:** GE durations are in seconds, so buffs are infinite GEs that the battle removes after N of the owner's turns.

## Consequences
- A skill that needs new *behaviour* (debuffs on enemies, charge-up turns, summons) needs either new fields in the definition or a subclass of `USGSkillAbility`. Adding an `AbilityClass` override field to the definition is the planned escape hatch.
- Costs don't show up as GAS "cost GE" assets in the editor. They are a number on the skill.

## Revisit when
- Skills start needing varied logic → per-skill ability subclasses (option 1 for those skills only).
- Status effects with turn durations multiply → a small "turn-duration" GE component or tag-driven system instead of the subsystem's list.
