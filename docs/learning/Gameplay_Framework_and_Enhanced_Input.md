# Learning: Gameplay Framework & Enhanced Input

Used by: [Exploration & Input](../systems/Exploration_and_Input.md). Work logs: [05](../_worklog/2026-11-25_05_m1-hero-controller-input.md), [07](../_worklog/2026-11-25_07_m1-encounters-formations.md).

## The concept in plain words
Unreal ships a fixed set of roles for "a game", and you subclass them instead of inventing your own:

| Class | Role | Software analogy |
| --- | --- | --- |
| **GameMode** | Rules of this level: which controller and pawn classes to use, how players join | App/bootstrap configuration |
| **PlayerController** | The player's "brain": receives input, decides what the player can do, persists across bodies | Session / input controller |
| **Pawn / Character** | The body in the world, possessed by a controller. `ACharacter` adds capsule + walking | View model + physics entity |
| **PlayerState / GameState** | Replicated data about a player / the match (mostly for multiplayer) | Shared state store |

**Enhanced Input** splits input into *what* and *how*:
- **Input Action** (`IA_`): an intent with a value type (bool, 1D, 2D axis). "Move" is an Axis2D.
- **Input Mapping Context** (`IMC_`): binds physical keys/sticks to actions, with **modifiers** (negate, swizzle axes, dead zone) and **triggers** (pressed, held, tap…).
- At runtime you **add/remove contexts** on the local player's subsystem. Code binds functions to *actions*, never to keys.

Think of contexts as switchable keymaps (like Vim modes), and actions as the commands those keymaps produce.

## How this project uses it
- `ASGGameMode` → `ASGPlayerController` → possesses `ASGHeroCharacter` (Blueprint subclasses hold the data).
- The **hero binds actions to functions** (`Move`, `Look`, `MouseLook`, `Jump`). The **controller decides which contexts are active**, per `ESGPlayMode`.
- Entering battle = `SetPlayMode(Battle)`: remove the exploration contexts and add the battle ones. The hero never checks "am I in battle?". Its actions simply stop firing.

## Why it was chosen here
- The Bible requires keyboard/mouse **and** gamepad. Enhanced Input lets one action have both bindings, with dead zones per device.
- Exploration, battle menus, the aim ring and parry need **different controls at different times**. Swapping contexts is the built-in way to do that.
- Putting mode logic in the controller survives pawn changes (the hero may get swapped or possessed differently in battle).

## Alternatives a UE developer would weigh
- **Legacy input (Action/Axis mappings in Project Settings):** deprecated in UE5. Simpler, but no runtime context swapping or per-binding modifiers.
- **Contexts added by the character (template style):** fine for one-mode games, awkward once modes exist.
- **One context with everything plus `if (bInBattle)` checks in code:** works for tiny games, but spreads mode checks everywhere.
- **Common UI input routing:** for menu-heavy games, layered on top of Enhanced Input. Worth revisiting for M2's battle menus.

## Questions to ask next time
1. How many distinct "control modes" will the game have? (More than 1 → contexts per mode.)
2. Does input need to outlive the body it controls? (Yes → controller owns the mode.)
3. Will players rebind keys? (Enhanced Input supports player-mappable keys.)

## Pitfalls and debugging
- **Nothing happens on a key:** is the context added (console: `showdebug enhancedinput`)? Is the action assigned in the Blueprint (look for `LogSG` warnings)?
- **The character slides after input is removed:** stop velocity explicitly (`StopMovementImmediately`).
- **Wrong GameMode in a level:** check World Settings → GameMode Override before the project default.
- `log LogSG Verbose` shows our play-mode switches.
