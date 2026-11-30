# Menus, Gear and Settings (post-slice feedback)

Built 2026-11-30 from the owner's first full playthrough. Three requests:
- A **Tab menu hub**: skills, inventory, accessories per character, and settings.
- **Accessory swaps in battle** that cost turns, with the beast's gear faster to swap than the hero's.
- **Effects that end**: skill buffs and particle effects must not last more than two turns or carry over after a win.

## Tab menu (`USGHubWidget`)
Opens with **Tab** (or gamepad **Start**) while exploring. It doesn't open over the title/end screens or in battle; battle has the Gear action instead.

| Tab | What it shows | Confirm |
| --- | --- | --- |
| **Skills** | Every skill in `DA_SG_HeroProgression`, learned or locked (unlock level), with its numbers | Puts a learned Beast Skill **in** or **out** of the battle menu |
| **Inventory** | Every accessory owned, worn or in the bag, plus a placeholder for items (consumables come later) | Wear it, or take it off |
| **Accessories** | The hero's 3 slots and the Rougarou's 3 slots | Opens a picker for that slot: `(empty)` or any owned accessory for it |
| **Settings** | See below | Toggles a switch, or starts editing a value (Left / Right change it, Confirm / Cancel finish) |

- **Keys:** Left / Right switch tabs, Up / Down move, Confirm acts. Cancel (Backspace / B) backs out one level and closes the menu from the top; Tab also closes it.
- **The skill loadout:** the battle menu holds `MaxActiveBeastSkills` Beast Skills (4, set on `BP_SGHero`). At Lv5 the hero knows 5, so one sits on the bench and the player picks which. A skill learned while the menu is full is benched automatically. Spirit Specials aren't limited.
- **Swapping in the Tab menu is free.** The world isn't paused, but the menu removes the movement contexts, so the hero stands still.

## Gear in battle
The action menu is now Attack, Beast Skill, Spirit Special, **Gear**, Item, Wait.
- **Gear** lists owned accessories that aren't worn. The message line shows what one gives, what it replaces, and how many turns it takes.
- **Cost:** `USGAccessoryDefinition.BattleSwapTurns`. When that is 0, the default by slot applies: **hero 2 turns, beast 1 turn** (`SGBattleSettings.HeroSwapTurns` / `BeastSwapTurns`).
- The turn you choose it is the first turn spent. For a 2-turn swap, the hero's next turn is spent automatically ("changing into …"), and the accessory goes on at the end of the last turn, with a "GEAR ON" pop-up.
- **If the battle ends mid-swap,** the change is called off and the accessory stays in the bag.

## Where accessories come from now
- **Starting gear:** worn: Saint Medal, Moon Collar. In the bag (`BP_SGHero.StartingInventory`): Cottonmouth Stud and Spanish Moss Collar, so Gear is usable from the first fight.
- **Pickups in the tunnels:** a pickup is worn at once if its slot is empty. Otherwise it goes in the bag, and the toast says "Tab to wear it".
- **Battle rewards** (`ASGEncounter.Rewards`): won accessories show on the victory line ("Found: …").

## Settings (`USGUserSettings`, a GameInstance subsystem)
Saved to the save slot `SGUserSettings` as soon as one changes. Gameplay code asks for scaled values (`PaceScale`, `DamageToHeroScale`…), so what "Hard" means lives in one file.

| Group | Setting | Effect |
| --- | --- | --- |
| Gameplay | Difficulty Story / Normal / Hard | Damage to the hero ×0.6 / 1 / 1.35, damage to enemies ×1.25 / 1 / 0.9 (`USGDamageExecution`) |
| | Battle speed Normal / Fast / Fastest | Pauses between turns ×1 / 0.6 / 0.35 |
| | Auto battle | The hero picks actions and aims by itself; you still parry |
| Assists | Aim ring speed Slow / Normal | The ring's clock runs ×0.7 (windows included) |
| | Parry assist | Orb windows open ×1.5 earlier; no lockout after a mistimed press |
| | Parry cue | The "!" over the hero while a window is open |
| Feel | Camera shake and sway | The battle camera modifier (from the next battle) and impact shakes |
| | Hit stop | The freeze on strong hits |
| Controls | Mouse / stick sensitivity, Invert Y | On top of `BP_SGHero`'s look tuning |
| Audio | Master volume | The audio device's volume. The slice has no sound yet |
| Display | Quality, window mode, VSync, frame limit | `UGameUserSettings` (saved in `GameUserSettings.ini`). Window mode only applies in a packaged build. In the editor, Quality changes the editor viewport too |
| | Reset to defaults | Everything except Display |

## Effects that end
- **The bug:** skill VFX were spawned fire-and-forget into the world. Several pack systems loop forever (`NS_Shield`, the Absorption effects), so they never ended and were still standing in the stage after the battle.
- **The fix:** every battle VFX now goes through `USGBattleSubsystem::SpawnEffect`, which tracks it:
  - **Bursts** (damage/heal impacts, boss phase change, beast eruption) are stopped after `SGBattleSettings.MaxEffectSeconds` (2.5 s).
  - **Buff auras** (Shadow Guard, Moonlit Fervor) are attached to the hero and stopped when the buff wears off.
  - **Battle end, retry and abort** destroy whatever is still alive (`ClearBattleEffects`; the log line "Battle effects cleared (n still alive)" shows how many).
- **Buff length:** `SGBattleSettings.MaxBuffTurns` = 2 caps every skill buff, whatever the skill asset says (the assets were set to 2 as well). Buffs are also removed when the battle ends, as before.
