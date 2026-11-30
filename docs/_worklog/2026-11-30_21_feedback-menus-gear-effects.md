# 2026-11-30 · 21 · Owner feedback: Tab menu, Gear in battle, effects that end, settings

## Task
The owner's first full playthrough:
- **Boss:** about 5 rounds by hand.
- **Mechanics:** work decently.
- **Requests:**
  - A menu during battle to swap accessories, taking the whole turn or a couple of turns depending on the accessory. Beast swaps faster than hero swaps.
  - A Tab menu hub to edit skills, inventory, accessories per character, and settings, "with even more things to go through".
  - Skills and particle effects last too long: limit them by turns, make sure nothing lasts more than two turns, and nothing carries over after a won battle.
  - Sound would be nice, but there are no assets: noted, not built.

## Result (builder-verified in PIE)
All of this was driven through the real input handlers with the new debug input replay.
- **Tab menu:** opens with Tab, and all four tabs render (captures).
  - **Skills:** "Rending Pounce is benched" (loadout 2/4 at Lv1).
  - **Inventory:** took the Moon Collar off and back on (stats removed, then re-applied).
  - **Accessories picker:** wore the Cottonmouth Stud in the empty Piercing slot. The header stats changed: ATK 30 → 35, DEF 15 → 13.
  - **Settings:** Difficulty → Hard, Battle speed → Fastest, saved. The long list scrolls (second build, captured), and Reset to defaults can be reached.
  - **Cancel / Tab** close the menu.
- **Gear in battle (fight 1):**
  - **Hero slot:** chose the Cottonmouth Stud: "Gear change … (2 turn(s))". Round 2 was spent automatically, then "equipped … Gear change done".
  - **Beast slot:** chose the Spanish Moss Collar: "(1 turn(s))". It went on the same turn, replacing the Moon Collar.
- **Effects and buffs** (auto battle, fights 1–3 and the boss):
  - **Shadow Guard:** "for 2 turn(s)" every time (the asset said 3; the cap and the asset now agree).
  - **Natural wear-off:** in the boss fight it "wore off" after 2 hero turns, 3 times.
  - **Cleanup:** after each victory the log reads "Battle effects cleared (n still alive)":
    - **0 after fight 1:** every burst had already been stopped by its 2.5 s cap.
    - **1 after fights 2 and 3:** that was the Shadow Guard aura from a buff still running when the fight ended. It was removed with the buff, so nothing carries over.
  - **Rewards:** "Victory reward: DA_Acc_IronSpurRing" (fight 1), CypressRosary (fight 2), MirrorShellCuff + WispBell (fight 3).
- **Boss in this run:** the auto-player LOST in round 16. Teleporting skipped all four tunnel pickups and the hero was Lv4, against Lv5 with full gear in the M8 run. Not a regression signal: the owner beat it by hand in about 5 rounds.
- C++ built with no warnings (3 builds: two C4458 shadowing errors fixed on the first). Debug settings restored: `DebugInputScript` empty, `bSkipTitleScreen` False, `bDebugAutoBattle` False. The test settings save was deleted.
- **Not verified by the builder:**
  - Real keyboard / gamepad presses: Tab and Start opening the menu (the replay calls the same handler).
  - How the Display settings behave in a packaged build.

## Changed
- **C++:**
  - New `SG/Core/SGUserSettings` (GameInstance subsystem + `USGSettingsSave`).
  - New `SG/UI/SGHubWidget` (the Tab menu).
  - `USGBattleSubsystem`:
    - `SpawnEffect` / `StopEffect` / `ClearBattleEffects`.
    - Buff auras and the `MaxBuffTurns` cap.
    - The Gear action (`SelectingGear`, `ProgressGearSwap`).
    - Victory rewards.
    - Pace scaling (`ThinkSeconds` / `GapSeconds`).
    - User auto battle and parry cue.
    - Aim speed.
  - `ASGHeroCharacter`:
    - The inventory (`AddAccessory`, `Unequip`, `GetOwnedAccessories`, `StartingInventory`).
    - The skill loadout (`MaxActiveBeastSkills`, `SetSkillActive`).
    - Look sensitivity and invert.
  - `USGAccessoryDefinition`: `BattleSwapTurns`, `GetSlotLabel`.
  - `ASGEncounter.Rewards`.
  - `ASGPlayerController`: Tab menu routing, `MenuAction`, debug input replay.
  - Smaller changes:
    - Difficulty in `USGDamageExecution`.
    - Parry assist in `USGParryHandler` and `USGAttackAbility`.
    - Hit stop and shake toggles in `SGImpactFeedback`.
    - Pickups go to the bag when the slot is taken.
    - Skill, boss-phase and beast VFX go through `SpawnEffect`.
  - Commandlet: `BuildMenuInput` and `-inputonly`.
- **Content:**
  - `IA_Menu`, mapped to Tab and gamepad Start in `IMC_SG_Explore` and `IMC_SG_Battle`.
  - 6 new accessories, one alternative per slot:
    - Cottonmouth Stud
    - Cypress Bead Rosary
    - Mirror-Shell Cuff
    - Iron Spur Ring
    - Spanish Moss Collar
    - Will-o'-Wisp Bell
  - `BP_SGHero.StartingInventory`: Cottonmouth Stud and Spanish Moss Collar.
  - Encounter rewards: fight 1 Iron Spur Ring, fight 2 Cypress Bead Rosary, fight 3 Mirror-Shell Cuff + Will-o'-Wisp Bell.
  - Shadow Guard and Moonlit Fervor `BuffTurns` 3 → 2.
- **Docs:**
  - [Menus, Gear & Settings](../systems/Menus_Gear_and_Settings.md).
  - README (Tab and Gear).
  - QUESTIONS Q6 (swap costs, 4-skill loadout).

## Design decisions
- **The bug behind "effects last too long":** fire-and-forget `SpawnSystemAtLocation` with looping pack systems (`NS_Shield`, Absorption). They never ended and stayed in the unloaded stage's location. Routing every battle effect through one tracked spawn is the fix; a per-skill "duration" field wouldn't have caught the beast's or the boss's effects.
- **Buff auras follow the buff, not a timer:** they are turn-based like the buff itself, so "≤ 2 turns" holds for both.
- **The swap is applied at the END of its last turn:** you're exposed while changing. If the battle ends mid-swap, it's called off.
- **The skill loadout (4 Beast Skills in battle)** gives "edit skills" a real choice. At Lv5 one skill is benched.
- **Display settings use `UGameUserSettings`** (the engine's own); everything else is in our save slot.
- **Debug input replay** (`SGBattleSettings.DebugInputScript`): my tools can't press keys in PIE. The replay goes through the same handlers as the keys, so the menus were tested for real. It stays empty for play.

## Mistakes fixed
- Shadowed names (`Owner`, `Slot` hide `AActor::Owner` / `UWidget::Slot`): C4458 build errors, renamed.
- A long Settings list ran into the footer at small viewport sizes: it now scrolls (an 18-line window around the cursor).

## Placeholders
- No sound (no assets). Master volume works for when there is some.
- The Tab menu is text on a veil, like the other screens.
- Items: an empty section in Inventory.

## Known issues / next steps
- The owner should play by hand:
  - Tab menu feel.
  - Gear costs (Q6).
  - Whether Hard / Story are the right strengths.
