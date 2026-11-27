# 2026-11-27 · 20 · M8 slice assembly: 4 fights, boss room, lighting, title and end screens

## Task
M8 scope:
- A dungeon layout with 3–4 encounters and a boss room
- A style lighting pass with fire/spell VFX
- Title and end screens

Done when someone else can play start to finish in 10–15 minutes. (Owner: run all milestones, check in after M8.)

## Result (builder-verified in PIE)
- **Title screen:** PIE opened on "SHADOWBOUND GULF" with Begin/Quit over the warm-lit start room ("Screen opened: title"). After the veil fix the text is crisp gold (capture).
- **Full auto playthrough** (`bSkipTitleScreen` + auto battle, parry 65%, the hero teleported room to room):
  - **Pickups:** all 4 picked up.
  - **Fight 1:** won in round 2 → Lv2.
  - **Fight 2:** won in round 3 → Lv3.
  - **Fight 3 (Glyph Gauntlet):** won in round 4 → Lv4. The Slinger's **Twin Volley** and the Bulwark's **Shield Slam** both came up, and **Shadow Guard** finally ran ("Buff Shadow Guard … for 3 turns").
  - **Boss (Xolotl Engine, Lv2 + 2 Lancers Lv3):** phase 2 at 50% HP, won in round 17 → **Lv5** (cap).
  - **End:** "Battle END", then **"Screen opened: end"** ("THE ENGINE FALLS SILENT", Play again / Quit), captured.
  - **Wall-clock with auto battle:** fights took 23 s, 47 s, 47 s and ~4 min. A human picking menus and aiming, plus walking, should land in the 10–15 min target. **That's an estimate; nobody has played it start to finish by hand yet.**
- C++ built with no warnings (three builds). No LogSG warnings.
- **Not verified by the builder:**
  - Begin / Play again / Quit **by hand** (my tools can't press keys in PIE).
  - Walking the new rooms by hand (collision of the cloned pieces, the opened doorway in room 05).
  - How the lighting looks across all rooms (only the start room, a stage and the boss room were captured).
  - **Packaging** (not run; see [Packaging a build](../learning/Packaging_a_Build.md)).

## Changed
- **C++:**
  - New `SG/UI/SGScreenWidget`.
  - `ASGPlayerController`: `ESGPlayMode::Menu`, `ShowTitleScreen` / `ShowEndScreen`, menu routing for Confirm/Navigate, Begin / Play again (`OpenLevel`) / Quit.
  - `ASGEncounter.bFinalEncounter`; the subsystem shows the end screen after the final win.
  - `SGBattleSettings.bSkipTitleScreen`.
- **Level `L_SG_Dungeon01`:**
  - Rooms 06 tunnel, 07 encounter, 08 tunnel and 09 boss room: **131 actors** cloned by script from rooms 03–05 and shifted on X.
  - Room 05's far wall opened: two `SM_wall_400` removed, room 03's `200 / door / 200` pieces copied in.
  - `ENC_Room07_Gauntlet`, `ENC_Room09_Boss` (`bFinalEncounter`); `ENC_Room05` now shows the Sentinel.
  - 2 more pickups.
  - Lighting pass: warm room lights, 11 braziers, glyph lights, red/purple boss room.
- **Data:** new `DA_Formation_Gauntlet`; `DA_Formation_BossTest` → "The Xolotl Engine" (boss Lv2, Lancers Lv3).
- **Docs:** [Slice Flow](../systems/Slice_Flow.md), [Packaging a build](../learning/Packaging_a_Build.md), README.

## Design decisions
- **Extend the existing level** instead of building a new one: the rooms repeat every 3200 cm, so cloning kept the kit's pieces aligned.
- **Menus reuse the battle input contexts** (same keys). There is no separate UI-mode input.
- **The end screen is triggered by an encounter flag,** not hard-coded to the boss, so a level designer can choose the final fight.
- **Play again reloads the level,** since the slice has no save system.

## Mistakes fixed
- **The screen veil was painted in `NativePaint` *over* the child widgets** and dimmed the text. It's now a full-screen `UImage` added first.
- **Long MCP scripts (the cloning) took over 2 minutes** and were moved to the background. They finished correctly; I waited for them before sending more editor commands.

## Placeholders
- Braziers are Shrine pottery + stylized fire.
- No music or SFX anywhere in the slice.
- The screens are text on a veil (no art).

## Known issues / next steps
- **Owner playtest of the whole slice by hand:** title → end, real timing, difficulty (the boss took 17 rounds with auto play), the new rooms' collision.
- **Packaging:** steps documented, not run.
- **Open:** QUESTIONS Q4 (stealing) and Q5 (respawns) are still post-slice.
