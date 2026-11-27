# 2026-11-27 · 18 · M6 skills, progression and accessories

## Task
Owner: commit and push M5, then "go through all the milestones and check in after M8".

M6 scope:
- Beast Skills in all 3 branches (1–2 each)
- Spirit Specials with costs
- XP and level-up unlocks
- Accessories for hero and beast with socket meshes

Done when a level-up unlocks a new skill, and an accessory changes stats and shows on the model.

## Result (builder-verified in PIE, with auto battle on)
- **Start:** the hero learned Rending Pounce, Spirit Howl and Loup-Garou Fury (Lv1). It equipped the Saint Medal (+25 HP on `neck_01`) and the Moon Collar (beast `neck_01`); the battle HUD showed HP **225**.
- **Pickup 1 (tunnel 02):** "Gator-Tooth Bracelet found and equipped (Hero) +4 ATK" (log and toast).
- **First fight:**
  - Rending Pounce hit for 44 (×1.6), costing 10 SR.
  - Loup-Garou Fury (3-ring special, 50 SR) took the kill.
  - Victory gave **+30 XP → LEVEL UP 1 → 2**, learning **Shadow Guard** and **Feu Follet**. Stats grew (212 HP base).
- **Pickup 2 (tunnel 04):** "Cypress Horn Ring found and equipped (Rougarou)".
- **Second fight:**
  - Feu Follet (all enemies, 70 SR) hit all three, killing the Melee and Ranged minions.
  - Pounce, then Fury finished the Super.
  - **+88 XP → Lv3**, learning **Bayou Rampage** and **Moonlit Fervor**.
- C++ built with no warnings. No LogSG warnings.
- **Not verified yet:**
  - **Heal and buff:** auto battle never chose Spirit Howl (HP never under 50%) or Shadow Guard (no Spirit on round 1). The auto rules are relaxed in M7 and these paths get forced there.
  - **The accessory meshes on the models:** not captured yet.
  - **The skill menus by hand.**

## Changed
- **New C++:**
  - `SG/Progression/` (`SGSkillDefinition`, `SGHeroProgression`, `SGAccessoryDefinition`, `SGAccessoryPickup`)
  - `SG/Abilities/SGSkillAbility`, `SG/Abilities/SGStatEffects`
  - `SG/UI/SGToastWidget`
- **`ASGHeroCharacter`:** level/XP, `AddXP`, `GrantUnlockedSkills`, `GetLearnedSkills`, `GetSkillSpec`, `Equip`, `BeginSupportPresentation`, `Progression`, `StartingAccessories`.
- **`ASGBeastActor`:** `PlaySupportAnimation`, `GetMesh`.
- **`ASGCombatUnit::InitializeStats`:** Health = the current MaxHealth (so accessory HP counts).
- **`USGBattleSubsystem`:**
  - `TurnState::SelectingSkill`, skill menus, `ExecuteSkill` (`TriggerAbilityFromGameplayEvent` on the chosen spec).
  - Timed buffs, victory XP and level-up message/pop-up, heal messages.
  - `PlayAutoTurn` uses skills; the HUD shows "Hero Lv2".
- **`USGEnemyDefinition.XPRewardPerLevel`.** **Settings:** `LevelUpHoldSeconds`.
- **`ASGPlayerController::ShowToast`.**
- **Tags:** `Event.Action.Skill`, `Data.Heal`, `Data.BuffMagnitude`, `Data.Stat.*`.
- **Content:**
  - 7 skill assets and `DA_SG_AimRing_Special` (3 rings).
  - `DA_SG_HeroProgression`, 6 accessory assets.
  - XP on the 4 enemy definitions; `BP_SGHero.Progression` / `StartingAccessories`.
  - 2 pickups in `L_SG_Dungeon01` (`Gameplay/Pickups`).
- **Docs:** [Skills, Progression and Accessories](../systems/Skills_and_Progression.md), [decision 0009](../decisions/0009-data-driven-skills.md), QUESTIONS (Q1 assumption).

## Design decisions
- **One ability class for every skill, the skill asset on the spec, and the cost from data** (decision 0009).
- **Buffs are infinite GEs that the battle removes after N of the owner's turns.**
- **Beast accessories go on the beast's mesh but change the hero's (shared) stats.** They hide with the beast.
- **Pickups equip on touch.** There is no inventory screen in the slice.
- **Q1 (beast slots), builder assumption:** Horn Ring (`head`), Collar (`neck_01`), Spine Charm (`spine_03`).

## UE concepts used
- `FGameplayAbilitySpec` SourceObject
- `TriggerAbilityFromGameplayEvent`
- `CheckCost` / `ApplyCost` overrides
- Infinite vs instant GameplayEffects and `RemoveActiveGameplayEffect`
- SetByCaller modifiers
- Target data from an actor array
- Attaching components to bones at runtime
- `UPrimaryDataAsset`

## Mistakes fixed
- **The build broke** on `for (x : { SGTags::A, SGTags::B })`: native gameplay tags can't be copied into an initializer list. Fixed with a `const FGameplayTag[]`.
- **MCP array edits:** a growing array must be set in two steps, using the *read-back* values for the existing elements, because float rounding makes them look "changed".
- **My scripted edit of the subsystem failed halfway** (tab depth). I resumed it from the failed step; no partial duplicates.

## Placeholders
- The accessory meshes are the Shrine jewelry pendants.
- The skill animations are Rampage emotes.
- There is no sound.

## Known issues / next steps
- Earring and Swamp Charm exist but aren't placed (M8 places more pickups).
- **Next: M7** enemies + boss.
