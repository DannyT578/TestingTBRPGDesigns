# Shadowbound Gulf: project docs

**Shadowbound Gulf** (working title) is a turn-based action RPG vertical slice in Unreal Engine 5.8.1. A Cajun hero is bound to a **Rougarou** spirit beast that erupts from the hero's shadow when battle starts. Hero and beast fight as **one combat unit** (shared stats, HP and turn) against ancient Mesoamerican cyber-robots in buried temple-labs. Attacks use a timed **aim ring**, enemy hits can be **parried** inside reaction windows, and parrying every hit of a combo (**Perfect Defense**) doubles your next turn.

These docs are written so you can reverse-engineer the project and learn to build games like it: what exists, how it connects, and *why* it was built that way.

## Current state (updated after every task)

| Milestone | Status |
| --- | --- |
| M0 Setup + inventory | **Done** (2026-11-25) |
| M1 Exploration skeleton | **Done** (2026-11-25) |
| M2 Combat core (+ battle stages, shatter transition) | **Done** (2026-11-26) |
| M3 Beast eruption | **Done** (2026-11-26) |
| M4 Aim ring (+ target marker) | **Done** (2026-11-27), awaiting owner playtest |
| M5 Parry (+ Perfect Defense, beast cover) | **Done** (2026-11-27), awaiting owner playtest. First playable demo = M0–M5 |
| M6 Skills + progression + accessories | **Done** (2026-11-27) |
| M7 Enemy variants + multi-phase boss | **Done** (2026-11-27) |
| M8 Slice assembly (4 fights, boss room, lighting, title/end screens) | **Done** (2026-11-27), awaiting owner playthrough |

**Playable now (the whole slice):** open `L_SG_Dungeon01` (the editor's startup map) and press Play. The title screen opens: choose **Begin**. Walk east through 4 rooms of the dungeon. Touch each machine to fight (3 fights, then the Xolotl Engine boss), and walk into the floating charms to wear them. Winning the boss fight shows the end screen. Battle keys: Space/Enter confirm (hold, then release for the aim ring), W/S or arrows to navigate, Backspace to cancel, **F / RB to parry**. **Tab** (gamepad Start) opens the menu: Skills, Inventory, Accessories, Settings. In battle, **Gear** changes an accessory (hero 2 turns, beast 1). See [Slice Flow](systems/Slice_Flow.md) and [Menus, Gear & Settings](systems/Menus_Gear_and_Settings.md).

When the stage appears, the **Rougarou** (Rampage stand-in) rises out of your shadow, linked to you by a long shadow on the floor. When you attack, your hero motions it on and it leaps at your target. It flinches when you're hit and sinks back into the shadow when the fight ends. **Wait** passes your turn.

The battle is turn-based:
- Speed decides the order.
- On your turn choose **Attack** → **Left/Right** moves a gold chevron over the target → **Confirm**.
- The **aim ring** appears around the enemy: **hold Confirm**, and **release** when the closing ring meets the inner one. Perfect ×1.5, Good ×1, Miss ×0.5 damage, with hitstop and camera shake on good hits.
- Enemies play their attack animations, crits come from Luck, and the dead stay down.
- Win and you're back where you touched the enemy. Lose and you get **Retry battle / Quit**.

Controls: [Battle Flow → Controls](systems/Battle_Flow.md#controls-battle).

System pages so far: [Exploration & Input](systems/Exploration_and_Input.md) · [Encounters & Formations](systems/Encounters_and_Formations.md) · [Battle Flow](systems/Battle_Flow.md) · [Beast](systems/Beast.md) · [Aim Ring](systems/Aim_Ring.md) · [Parry & Reactions](systems/Parry_and_Reactions.md) · [Skills, Progression & Accessories](systems/Skills_and_Progression.md) · [Enemies & Boss](systems/Enemies_and_Boss.md) · [Slice Flow](systems/Slice_Flow.md) · [Menus, Gear & Settings](systems/Menus_Gear_and_Settings.md).

## Reading order

1. **This page**, then [ARCHITECTURE](ARCHITECTURE.md): the whole project on one page.
2. [Learning: GAS Guide](learning/GAS_Guide.md): the backbone of combat. Read it before any combat code.
3. [GLOSSARY](GLOSSARY.md): look up Unreal/GAS terms as you meet them.
4. [Decisions](decisions/): why the big choices were made (engine version, git layout…).
5. [systems/](systems/): one reference page per system, added as each is built.
6. [_worklog/](_worklog/): the builder's raw log, one entry per task. Use it to see exactly what changed and when.
7. [ASSET_INVENTORY](ASSET_INVENTORY.md): what's in `/Content`, what we use, and how to reinstall the packs.
8. [QUESTIONS](QUESTIONS.md): open questions for you.

## How the docs are organised

| Folder / page | Kind | Contents |
| --- | --- | --- |
| `ARCHITECTURE.md` | Overview | Mermaid diagram of all systems and how they call each other |
| `systems/<system>.md` | **System reference** (what exists) | Purpose, where it lives, connections, tuning, lifecycle, how to extend, gotchas |
| `learning/<topic>.md` | **Learning notes** (why) | The UE concept, how we use it, alternatives, the decision process, debugging |
| `decisions/NNNN-<title>.md` | Decision records | Context · options · decision · why · consequences · revisit when |
| `_worklog/` | Builder log | Written by the builder after every task. The docs are derived from it plus the git diff |

## The Project Bible

The design source of truth is the **Project Bible** in the owner's prompt pack (`Shadowbound Gulf — UE5 Agent Prompt Pack.md`). Decisions made since then are recorded in [decisions/](decisions/). Answers to the pack's open questions (2026-11-25):

- Hero + beast: **Cajun hero + Rougarou** (Rampage model as stand-in, Manny as hero placeholder).
- Battle transition: originally an **in-level arena**; changed on 2026-11-26 to streamed **battle stages** behind an E33-style shatter ([0005](decisions/0005-battle-stages.md)).
- Aim ring: **one ring per attack**, code supports ring sequences for later combos.
- Perfect Defense reward: **doubled next turn only** (no counterattack).
- Stats: SR = Spirit Reserve. Luck → crits + rare steals. Speed → turn order + steal success (A8).
- Encounters: a free-roam enemy points at a battle **formation**, and the same model can start different battles ([0003](decisions/0003-enemy-formation-encounter-split.md)).
- Still open: beast accessory slots (before M6), enemy roles + boss model (before M7), respawning (Q5), stealing design (Q4). See [QUESTIONS](QUESTIONS.md).

## Project layout

```
/Source/TestingTBRPGDesigns/   C++ game module (SG-prefixed classes from M1 on)
/Content/_SG/                  All Shadowbound Gulf content (Characters, Beasts, Enemies, Combat, UI, VFX, Maps, Data)
/Content/<pack folders>/       Marketplace packs. Never edited, not in git (see ASSET_INVENTORY)
/Config/                       Project settings (.ini)
/docs/                         You are here
```
