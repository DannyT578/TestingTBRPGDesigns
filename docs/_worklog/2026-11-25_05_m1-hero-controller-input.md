# 2026-11-25 · 05 · Hero, controller, GameMode + Enhanced Input (M1 task 1)

## Task
Create the C++ gameplay-framework classes for exploration (GameMode, PlayerController, combat-unit base, hero character), their Blueprint subclasses, and project-owned Enhanced Input assets. Manny is the placeholder hero. Keyboard/mouse and gamepad.

## Result
- C++ compiles: **0 warnings, 0 errors** (second build. The first failed on include paths, see Design decisions).
- Blueprints created, compiled and saved: `BP_SGHero`, `BP_SGPlayerController`, `BP_SGGameMode`. Every assigned property was read back from the class defaults and matches.
- `L_SG_Dungeon01` created as a copy of the template level (floor + lighting) with its GameMode override set to `BP_SGGameMode`. Task 2 replaces its contents with the corridor.
- **PIE (run by the builder):** `BP_SGHero_C_0` and `BP_SGPlayerController_C_0` spawn in the PIE world. The hero appears at the PlayerStart (0, 0, 302) and stands stable. The log shows **no `LogSG` warnings**, which means all four input actions and both mapping contexts were assigned and found at runtime.
- **NOT verified by the builder: actual movement, look and jump.** The MCP key tool sends a press and release in the same frame and can't hold a key. Three W taps didn't move the hero, which is expected for zero-length taps and may also be a focus issue. The **owner playtest** below is required to close this task.

Owner playtest (about 30 seconds): open `/Game/_SG/Maps/L_SG_Dungeon01` → Play → click into the viewport:
- WASD / arrow keys move relative to the camera. The body turns toward its movement direction.
- The mouse orbits the camera. On a gamepad: left stick moves, right stick looks, A jumps.
- Space jumps. Holding it jumps higher than tapping.

## Changed
- New C++ (`Source/TestingTBRPGDesigns/SG/`): `Core/SGLog.h/.cpp`, `Core/SGGameMode.h/.cpp`, `Core/SGPlayerController.h/.cpp`, `Characters/SGCombatUnit.h/.cpp`, `Characters/SGHeroCharacter.h/.cpp`.
- `TestingTBRPGDesigns.Build.cs`: `PublicIncludePaths.Add(ModuleDirectory)`.
- New content:
  - `/Game/_SG/Input/Actions/IA_Move`, `IA_Look`, `IA_MouseLook`, `IA_Jump` (duplicated from the template)
  - `/Game/_SG/Input/IMC_SG_Explore`, `IMC_SG_MouseLook` (duplicated, re-pointed at the `_SG` actions)
  - `/Game/_SG/Characters/Hero/BP_SGHero`, `/Game/_SG/Core/BP_SGPlayerController`, `/Game/_SG/Core/BP_SGGameMode`
  - `/Game/_SG/Maps/L_SG_Dungeon01` (copy of `Lvl_ThirdPerson`)
- Deleted from disk (editor closed): `Content/Maps/TurnBasedTestingMap.umap`, the leftover from task 4.

## Design decisions
- **The controller owns mapping contexts; the character owns bindings.** The hero only says "when Move fires, move". The controller decides which contexts are active, so battle mode (task 3) can remove the exploration context and add a battle one without the hero checking "am I in battle?". Rejected: adding contexts in the character's `PossessedBy` (the template's approach), which ties input modes to whichever body is possessed.
- **`ASGCombatUnit` exists already, though empty.** The hero and enemies share it from day one, so M2 adds the ASC and attributes in one place without re-parenting Blueprints (re-parenting is possible but risks losing overridden component values).
- **Abstract C++ classes, concrete Blueprints.** `ASGHeroCharacter` is `Abstract`, so nobody places a hero without a mesh or input assets. Data lives in `BP_SGHero`.
- **Separate stick and mouse look actions with their own sensitivity.** Mouse delta and stick rate are different units. One shared multiplier always feels wrong on one of them.
- **Jump on Started/Completed, not Triggered.** That gives variable jump height through `StopJumping`, and avoids re-triggering a jump every frame the button is held.
- **Null-checked bindings with `LogSG` warnings.** `BindAction` with a null action asserts. Guarding it turns a setup mistake into a readable warning instead of an editor crash.
- **Include paths from the module root (`SG/Core/...`).** The first build failed with `C1083 Cannot open include file 'SG/...'`. UBT doesn't put the module root on the include path by default. Fix: `PublicIncludePaths.Add(ModuleDirectory)`. Rejected: bare includes (`"SGLog.h"`), which need every subfolder added and become ambiguous as the tree grows.
- **Input assets duplicated into `_SG` instead of referencing `/Game/Input`.** It follows the "own your content" rule, so later tuning (dead zones, battle actions) doesn't modify template assets.
- **Manny mesh offset `z = -96`.** Matches the capsule half-height of 96 so the feet sit on the ground. (The template uses Quinn with a different capsule.)

## UE concepts used
- Gameplay framework: GameMode → PlayerController → possessed Pawn/Character. World Settings **GameMode Override** beats the project's global default.
- Enhanced Input: Input Actions (value type Axis2D / Boolean), Mapping Contexts with modifiers (Swizzle, Negate, DeadZone), `UEnhancedInputLocalPlayerSubsystem::AddMappingContext`, `ETriggerEvent` (Triggered / Started / Completed).
- `CreateDefaultSubobject`, `SetupAttachment`, spring arm + camera, `bUsePawnControlRotation`, `bOrientRotationToMovement`.
- Blueprint class defaults (CDO) and inherited component overrides (`CharacterMesh0`).

## Placeholders
- Hero mesh: `SKM_Manny_Simple` + `ABP_Unarmed` (template).
- `L_SG_Dungeon01` still holds the template level's geometry until task 2.
- Project-wide `GlobalDefaultGameMode` is still `BP_ThirdPersonGameMode`. Our map overrides it per level.

## Known issues / next steps
- ~~Owner playtest of movement, look and jump.~~ **Done 2026-11-25: owner confirmed "movement works".**
- An editor notification "2 changes to source content files have been detected… Import?" appeared during the session. Not caused by this task. Left for the owner to decide.
- Next: M1 task 2, greybox corridor from Modular SciFi Station in `L_SG_Dungeon01`.
