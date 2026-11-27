# System: Exploration & Input

> Built in M1 (tasks 1–2). Verified against the source on 2026-11-25. Related: [Encounters & Formations](Encounters_and_Formations.md) · [Battle Flow](Battle_Flow.md) · [ARCHITECTURE](../ARCHITECTURE.md) · learning note [Gameplay Framework & Enhanced Input](../learning/Gameplay_Framework_and_Enhanced_Input.md)

## Purpose
Lets the player walk the dungeon as the hero in third person (keyboard/mouse or gamepad). It also owns the idea of a **play mode** (Exploration vs Battle): which set of controls exists at any moment.

## Where it lives

| Piece | Kind | Path |
| --- | --- | --- |
| `ASGGameMode` | C++ | `Source/TestingTBRPGDesigns/SG/Core/SGGameMode.h/.cpp` |
| `ASGPlayerController` (+ `ESGPlayMode`, `FSGInputContextEntry`) | C++ | `SG/Core/SGPlayerController.h/.cpp` |
| `ASGCombatUnit` (abstract base) | C++ | `SG/Characters/SGCombatUnit.h/.cpp` |
| `ASGHeroCharacter` (abstract) | C++ | `SG/Characters/SGHeroCharacter.h/.cpp` |
| `LogSG` | C++ log category | `SG/Core/SGLog.h/.cpp` |
| `BP_SGGameMode`, `BP_SGPlayerController` | Blueprint | `/Game/_SG/Core/` |
| `BP_SGHero` (Manny placeholder) | Blueprint | `/Game/_SG/Characters/Hero/` |
| `IA_Move`, `IA_Look`, `IA_MouseLook`, `IA_Jump` | Input Actions | `/Game/_SG/Input/Actions/` |
| `IMC_SG_Explore`, `IMC_SG_MouseLook` | Input Mapping Contexts | `/Game/_SG/Input/` |
| `L_SG_Dungeon01` | Level | `/Game/_SG/Maps/` (layout: see [work log 06](../_worklog/2026-11-25_06_m1-greybox-dungeon.md)) |

Class hierarchy:

```mermaid
classDiagram
    ACharacter <|-- ASGCombatUnit
    ASGCombatUnit <|-- ASGHeroCharacter
    ASGHeroCharacter <|-- BP_SGHero
    APlayerController <|-- ASGPlayerController
    ASGPlayerController <|-- BP_SGPlayerController
    AGameModeBase <|-- ASGGameMode
    ASGGameMode <|-- BP_SGGameMode
    class ASGCombatUnit{
      <<abstract>>
      M2: AbilitySystemComponent + USGAttributeSet
    }
    class ASGPlayerController{
      ExplorationContexts[]
      BattleContexts[]
      SetPlayMode(ESGPlayMode)
    }
```

## How it connects
- **Startup:** the level's World Settings (or the project default) choose `BP_SGGameMode`. It spawns `BP_SGPlayerController`, which possesses a `BP_SGHero` at the PlayerStart.
- **Input path:** a key press, then Enhanced Input checks the *active mapping contexts* (owned by the controller). A matching *Input Action* fires, and the hero's bound function runs (`Move`, `Look`, `MouseLook`, `Jump` / `StopJumping`).
- **Play mode:** `ASGPlayerController::SetPlayMode(Battle)` removes the exploration contexts, adds the battle contexts (empty in M1) and stops the hero's velocity. `SetPlayMode(Exploration)` reverses it. It's called by [`USGBattleSubsystem`](Battle_Flow.md).
- **Logs:** `LogSG` warns about unassigned input actions/contexts and logs every play-mode change.

## Data and tuning

| What | Where |
| --- | --- |
| Walk speed, turn rate, jump height, air control, braking | `BP_SGHero` → Character Movement component |
| Camera distance | `BP_SGHero` → CameraBoom → Target Arm Length |
| Stick / mouse sensitivity (X = yaw, Y = pitch) | `BP_SGHero` → Input → Sensitivity |
| Which keys do what, dead zones | `IMC_SG_Explore`, `IMC_SG_MouseLook` |
| Which contexts each mode uses (+ priority) | `BP_SGPlayerController` → Input → Exploration / Battle Contexts |
| Hero mesh / animation | `BP_SGHero` → Mesh (`SKM_Manny_Simple` + `ABP_Unarmed`) |

## Lifecycle
Controller and hero are created at level start and live for the whole level. Contexts are added in the controller's `BeginPlay` (for the starting mode, Exploration) and swapped on every `SetPlayMode`.

## Extending it
- **New exploration action** (e.g. Interact): create `IA_Interact`, map it in `IMC_SG_Explore`, add a `UInputAction*` property plus a bind in `ASGHeroCharacter::SetupPlayerInputComponent`, and assign it in `BP_SGHero`.
- **New play mode** (e.g. Menu): add an enum value, a context array, and a case in `ContextsFor`.
- **Real hero model:** change the mesh/anim class in `BP_SGHero`. No code changes.

## Gotchas
- `BindAction` with a null action asserts. That's why bindings are guarded and log a warning instead.
- Removing a context doesn't stop momentum. `SetPlayMode(Battle)` calls `StopMovementImmediately`.
- The World Settings **GameMode Override** of a level beats the project default. `L_SG_Dungeon01` sets it explicitly.
- Kit walls are one-sided. See [work log 06](../_worklog/2026-11-25_06_m1-greybox-dungeon.md) for the placement rules.
