# Open questions

Questions for the owner (or builders). Answered questions move to the bottom with the answer and date.

## Open

| # | Question | Needed before | Context |
| --- | --- | --- | --- |
| Q1 | What accessory slots does the beast have (horn rings, collar, chains, charms…)? | M6 (built with an assumption) | Hero slots are fixed by the Bible: piercing, necklace, bracelet. **Builder assumption (M6):** Horn Ring (`head`), Collar (`neck_01`), Spine Charm (`spine_03`). It's one enum (`ESGAccessorySlot`), so it's easy to change. |
| Q2 | Which Minion variants map to which roles, and which model is the boss? | M7 (built with a builder decision) | **Builder decision (M7):** Melee → Jade Lancer, Ranged → Obsidian Slinger, Siege → Gilded Bulwark, Super → Quetzal Sentinel; boss = Super minion ×1.35 "Xolotl Engine" (2 phases). See [Enemies and Boss](systems/Enemies_and_Boss.md). Prime Helix is still free for a future boss. |
| Q5 | Free-roam enemy **respawning**: when does a defeated free-roam enemy come back (never / on map reload / at a rest point / on a timer), and does it bring the same formation or a new one? | Before M8 (owner: "we may get into that later") | Owner's formation idea (2026-11-25): a list of battle formations, each saying which enemies spawn in battle and at what level, tied to the free-roam enemy you touch. The same free-roam model can lead to entirely different formations. |
| Q6 | Gear swap costs and the skill loadout: are hero 2 turns / beast 1 turn right, should some accessories cost more (`BattleSwapTurns`), and is a 4-Beast-Skill battle menu the limit you want? | Owner playtest | **Builder decision (post-slice feedback, 2026-11-30):** hero 2, beast 1, every accessory on the default. The battle menu holds 4 Beast Skills (Lv5 knows 5, so one is benched in the Tab menu). Settings: `SGBattleSettings` Gear section, `BP_SGHero.MaxActiveBeastSkills`. |
| Q4 | Stealing: is it its own action in the menu (e.g. a Beast Skill or a "Steal" command), and what can be stolen (normal + rare item per enemy)? | When stealing is scheduled (not in M0–M5) | Follows from A8. The slice's Item action is stubbed, so stealing isn't in the first demo unless you want it there. |

## Answered

| # | Question | Answer | Date |
| --- | --- | --- | --- |
| A1 | Engine version: revert to 5.7? | Stay on 5.8.1. All packs load (see [decision 0001](decisions/0001-stay-on-ue-5-8.md)). | 2026-11-25 |
| A2 | Hero and beast identity | Cajun hero + Rougarou | 2026-11-25 |
| A3 | Battle transition | In-level arena | 2026-11-25 |
| A4 | Aim-ring scope | One ring per attack, code supports sequences | 2026-11-25 |
| A5 | Perfect Defense counterattack? | No. Doubled turn only | 2026-11-25 |
| A6 | May the four unlisted packs be used (AbsorbtionFX, FXVarietyPack, FreeAnimationLibrary, Stone_Golem)? | Yes, all four | 2026-11-25 |
| A7 | Old prototype work | Delete `TurnBasedGameSystems` and `TurnBasedTestingMap`, keep the font and the camera-sway C++ | 2026-11-25 |
| A9 | What happens when you lose a battle? | **(b) Game-over screen** with "Retry battle" / "Quit". | 2026-11-25 |
| A8 | (Q3) What were SR and Luck in the old stat table? | **SR = Spirit Reserve**, the Spirit meter. **Luck** drives crit chance and the chance to steal *rare* items. **Speed** (agility) drives turn order and also the chance a steal succeeds, mixed with RNG. | 2026-11-25 |
