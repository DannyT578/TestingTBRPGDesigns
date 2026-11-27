# Slice Flow: from title to end screen

**Purpose (M8):** the whole vertical slice as one playthrough:

title screen → walk the dungeon → 3 fights → boss → end screen

Built in M8 (2026-11-27).

## The route through `L_SG_Dungeon01`

| Room (outliner folder) | X range | What's there |
| --- | --- | --- |
| 01 Start room | 0–1200 | PlayerStart, a brazier |
| 02 Tunnel | 1200–2750 | Pickup: **Gator-Tooth Bracelet** (+4 ATK, hero) |
| 03 Encounter room | 2750–4450 | **Fight 1 "Lone Siege Minion"**: Gilded Bulwark Lv1 (orb salvo / shield slam) |
| 04 Tunnel | 4450–5950 | Pickup: **Cypress Horn Ring** (+3 ATK, beast) |
| 05 Encounter room | 5950–7650 | **Fight 2 "Minion Ambush"**: Jade Lancer, Obsidian Slinger, Quetzal Sentinel (Lv2) |
| 06 Tunnel (M8) | 7650–9150 | Pickup: **Gris-Gris Earring** (+4 Luck, hero) |
| 07 Encounter room (M8) | 9150–10850 | **Fight 3 "Glyph Gauntlet"**: Jade Lancer Lv3, Obsidian Slinger Lv3, Gilded Bulwark Lv2 |
| 08 Tunnel (M8) | 10850–12350 | Pickup: **Swamp Charm** (+2 SPD +2 LCK, beast) |
| 09 Boss room (M8) | 12350–14050 | **Final fight "The Xolotl Engine"**: boss Lv2 + 2 Jade Lancers Lv3, on `L_SG_Stage_Boss`. `bFinalEncounter` = end screen |

- **Level curve:** in the builder's auto run the hero went Lv1 → 2 → 3 → 4 → 5 (the cap), one level per fight.
- **Accessories:** the hero starts with the Saint Medal and the Moon Collar, and all 6 accessories are worn by the boss fight.

## Pieces

| Piece | Where | Role |
| --- | --- | --- |
| `USGScreenWidget` | `SG/UI/SGScreenWidget.h` | Full-screen card: veil, title, subtitle, menu, footer |
| `ASGPlayerController` (screens) | `SG/Core/SGPlayerController.cpp` | `ESGPlayMode::Menu` (battle contexts for Confirm/Navigate). Title at `BeginPlay`: **Begin** / **Quit**. End screen: **Play again** (reloads the level) / **Quit** |
| `ASGEncounter.bFinalEncounter` | `SG/Encounters/SGEncounter.h` | Set on `ENC_Room09_Boss`. Winning it shows the end screen ~2 s after returning to the dungeon |
| `SGBattleSettings.bSkipTitleScreen` | Project Settings | Debug: start straight in exploration (automated tests) |
| Rooms 06–09 | outliner `Greybox/06…09` | Cloned from rooms 03–05 with an MCP script (static meshes + point lights, shifted on X). Room 05's far wall was opened with room 03's doorway pieces |
| Lighting pass | outliner `Lighting/Ambience/*` + room lights | Warm room lights; braziers (Shrine `SM_Pottery_d` + Vefects `NS_Stylized_Fire_01_Infinite` + orange light); a jade glyph light per fight room; the boss room has red light and purple Mystic fire |

## Tuning the slice
- **Difficulty:** the formation levels (`/Game/_SG/Data/Formations`), the enemy stats/XP (`DA_Enemy_*`), and `DA_SG_HeroProgression`.
- **Pacing:** the battle settings `EnemyThinkSeconds`, `TurnGapSeconds`, `VictoryHoldSeconds`, `LevelUpHoldSeconds`.
- **Mood:** the `Lighting/Ambience` actors.

## Gotchas
- Menus reuse the **battle input contexts**, so they have the same keys: Space/Enter/A to confirm, W/S/arrows/stick to move.
- **Play again** reloads `L_SG_Dungeon01`, so everything resets, level included. There's no save system in the slice.
- My automated tests can't press keys in PIE. They run with `bSkipTitleScreen` and `bDebugAutoBattle`; both are restored to off afterwards.
