# Skills, Progression and Accessories

**Purpose (M6):**
- **Skills:** the hero commands the Rougarou with **Beast Skills** in three branches (Support, Defend, Attack) and spends Spirit on **Spirit Specials**.
- **Progression:** victories give **XP**, and levels unlock new skills. The beast never evolves (Bible); only what you can ask of it grows.
- **Accessories:** the hero and the beast each wear **accessories** that change the shared stats and show on the model.

Built in M6 (2026-11-27).

## Where it lives

| Piece | Where | Role |
| --- | --- | --- |
| `USGSkillDefinition` | `SG/Progression/SGSkillDefinition.h`, assets `/Game/_SG/Data/Skills/DA_Skill_*`, `DA_Special_*` | One skill as data: category, unlock level, Spirit cost, targeting, effect (damage / heal / buff) and its numbers, aim ring, beast animation, impact VFX |
| `USGSkillAbility` | `SG/Abilities/SGSkillAbility.h` | The ONE ability class that runs every skill. Granted once per learned skill, with the skill asset as the spec's **SourceObject** |
| `USGHeroProgression` | `SG/Progression/SGHeroProgression.h`, `/Game/_SG/Data/DA_SG_HeroProgression` | XP per level (level cap = entries + 1) and the list of learnable skills |
| `USGAccessoryDefinition` | `SG/Progression/SGAccessoryDefinition.h`, `/Game/_SG/Data/Accessories/DA_Acc_*` | Slot, stat bonus, mesh, bone, offset |
| `ASGAccessoryPickup` | `SG/Progression/SGAccessoryPickup.h`, placed in `L_SG_Dungeon01` → `Gameplay/Pickups` | Walk into it and it's equipped (no inventory screen in the slice) |
| `USGStatEffects` | `SG/Abilities/SGStatEffects.h` | `USGHealEffect`, `USGBuff{Attack,Defense,Speed}Effect`, `USGAccessoryEffect`: fixed shapes, SetByCaller amounts |
| `ASGHeroCharacter` (progression part) | `SG/Characters/SGHeroCharacter.cpp` | Level, XP, `AddXP`, `GrantUnlockedSkills`, `Equip` |
| `USGBattleSubsystem` (skills part) | `SG/Battle/SGBattleSubsystem.cpp`, "Skills (M6)" | Skill menus, `ExecuteSkill`, turn-counted buffs, victory XP, auto-battle skill use |
| `USGToastWidget` | `SG/UI/SGToastWidget.h` (`ASGPlayerController::ShowToast`) | One-line notices in exploration ("Gator-Tooth Bracelet found and equipped") |

## How it connects

```mermaid
flowchart LR
    Prog[DA_SG_HeroProgression<br/>XP table + skill list] -->|level reached| Grant[Hero GrantUnlockedSkills<br/>GiveAbility: USGSkillAbility,<br/>SourceObject = skill]
    Menu[Battle menu<br/>Beast Skill / Spirit Special] --> Pick[skill list -> target -> aim ring]
    Pick -->|TriggerAbilityFromGameplayEvent<br/>THIS spec, payload = targets + grade| Ability[USGSkillAbility]
    Ability -->|CheckCost / ApplyCost| Spirit[Spirit -= SpiritCost]
    Ability -->|Damage| Dmg[USGDamageEffect x DamageMultiplier]
    Ability -->|Heal| Heal[USGHealEffect]
    Ability -->|Buff| Buff[USGBuff*Effect, infinite] -->|RegisterTimedBuff| Turns[battle counts the owner's turns,<br/>removes it]
    Win[Victory] -->|XPRewardPerLevel x level per enemy| XP[Hero AddXP] --> Prog
    Acc[Accessory pickup / StartingAccessories] -->|Equip| AccGE[USGAccessoryEffect, infinite] & Mesh[static mesh on hero/beast bone]
```

**Why one ability class for every skill:**
- Each skill is still its own GAS **spec**, so it has its own cost check and shows in `showdebug abilitysystem`.
- A designer adds a skill by making a data asset and listing it in the progression. No Blueprint, no code.
- `TriggerAbilityFromGameplayEvent(SpecHandle, …)` runs exactly the chosen spec. An `AbilityTriggers` tag would fire every granted skill at once. See [decision 0009](../decisions/0009-data-driven-skills.md).

**Cost:** `USGSkillAbility` overrides `CheckCost`/`ApplyCost` and reads `SpiritCost` from the skill asset. GAS refuses an unaffordable skill on its own. The Spirit is spent through `USGSpiritGainEffect` with a negative amount, the same GE that parries use to *gain* Spirit.

**Buffs last turns, not seconds:** GameplayEffect durations are real time, so a buff is an *infinite* GE, and the battle subsystem counts the owner's turns (`RegisterTimedBuff`, `TickTimedBuffs` in `EndTurn`). Buffs are removed at the battle's end, retry or abort.

## The slice's content

| Skill | Branch | Lv | SR | Effect |
| --- | --- | --- | --- | --- |
| Rending Pounce | Attack | 1 | 10 | one enemy ×1.6 (aim ring) |
| Bayou Rampage | Attack | 3 | 25 | all enemies ×0.9 |
| Shadow Guard | Defend | 2 | 10 | +8 Defense, 3 turns (Rampage taunt, NS_Shield) |
| Spirit Howl | Support | 1 | 20 | heal 35% HP (Rampage roar, NS_Absorption_Green) |
| Moonlit Fervor | Support | 3 | 15 | +8 Attack, 3 turns (Enrage, NS_Absorption_Red) |
| Loup-Garou Fury | Spirit Special | 1 | 50 | one enemy ×2.6, **3-ring sequence** (`DA_SG_AimRing_Special`) |
| Feu Follet | Spirit Special | 2 | 70 | all enemies ×1.5 (Vefects poison fire on each) |

- **XP to next level:** 25 / 60 / 110 / 180 (cap Lv5).
- **XP rewards:** Siege 30, Melee 12, Ranged 12, Super 20, each × enemy level.
- So the first fight gives Lv2, and the second fight gives Lv3.

| Accessory | Slot | Bonus | Where |
| --- | --- | --- | --- |
| Saint Medal | Hero necklace (`neck_01`) | +25 HP | worn from the start |
| Gris-Gris Earring | Hero piercing (`head`) | +4 Luck | (not placed yet) |
| Gator-Tooth Bracelet | Hero bracelet (`hand_l`) | +4 ATK | pickup in tunnel 02 |
| Moon Collar | Beast collar (`neck_01`) | +3 DEF, +10 SR | worn from the start |
| Cypress Horn Ring | Beast horn (`head`) | +3 ATK | pickup in tunnel 04 |
| Swamp Charm | Beast spine charm (`spine_03`) | +2 SPD, +2 LCK | (not placed yet) |

Meshes are the Shrine pack's `SM_Jevelry_a/b/c`, scaled per accessory. Beast slots are a **builder assumption** ([QUESTIONS](../QUESTIONS.md) Q1).

## Controls
- **Beast Skill** or **Spirit Special** in the action menu opens the skill list. Up/Down highlights a skill (its description shows in the message line), and **Confirm** picks it.
- Unaffordable skills are greyed out. Picking one says "Not enough Spirit — parry to fill the meter".
- **Single-target:** choose the target, then the aim ring.
- **All-enemy:** goes straight to the ring, on the middle enemy.
- **Self:** no ring.
- **Cancel** steps back: ring → target → skill list → actions.

## Extending it
- **A new skill:** create a `USGSkillDefinition` asset in `/Game/_SG/Data/Skills` and add it to `DA_SG_HeroProgression.Skills`. If it needs behaviour the definition can't express (e.g. a debuff on enemies, a multi-turn charge), subclass `USGSkillAbility` and give the definition an `AbilityClass` field.
- **A new accessory:** create a `USGAccessoryDefinition` asset. Either drag an `ASGAccessoryPickup` into the level and set its `Accessory`, or add it to `BP_SGHero.StartingAccessories`.
- **A new stat:** add it to `USGAttributeSet`, `FSGUnitStats`, a `Data.Stat.*` tag and `USGAccessoryEffect`.

## Gotchas
- **Accessory HP counts toward "full":** `ASGCombatUnit::InitializeStats` sets Health to the *current* MaxHealth (base + accessory modifiers). The hero equips its starting accessories, then re-initializes, so the bonus applies.
- **Level-ups heal** (stats are re-initialized at the new level).
- **Spirit resets to 0** whenever stats are re-initialized (each battle start after a win, a retry, a level-up).
- `TriggerAbilityFromGameplayEvent` returns false when the cost check fails. The subsystem then shows "can't be used now" and ends the turn.
- **Ring sequences average their multipliers but grade by the worst ring.** A special with Perfect, Good and Miss rings shows "Miss" at ×1.0.
