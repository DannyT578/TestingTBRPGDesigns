# 2026-11-25 · 02 · C++ module + GAS plugin (M0 task 2)

## Task
Enable the Gameplay Abilities plugin, add the GAS (and other upcoming) modules to the game module's `Build.cs`, create the `/docs` tree, and confirm the project compiles.

## Result
- The project already was a C++ project (module `TestingTBRPGDesigns`), so no new class was needed to create a `Source/` module.
- The `GameplayAbilities` plugin is enabled in the `.uproject`.
- The game module depends on GAS, GameplayTags, GameplayTasks, EnhancedInput, UMG, Slate and SlateCore.
- The editor target builds in UE 5.8: **Result: Succeeded, 0 warnings, 0 errors** (two full builds, the second after the include-order fix).
- `/docs/systems`, `/docs/learning`, `/docs/decisions` exist (with `.gitkeep` so git keeps them while empty); `/docs/_worklog` already existed.

How to check: open the editor → **Edit → Plugins**, search "Gameplay Abilities", it is ticked. Compile from the IDE or with
`Engine\Build\BatchFiles\Build.bat TestingTBRPGDesignsEditor Win64 Development -Project=<path to .uproject>`.

Not tested in PIE: there is no gameplay yet to test. Verified by compiling only.

## Changed
- `/TestingTBRPGDesigns.uproject`: added plugin `GameplayAbilities` (enabled).
- `/Source/TestingTBRPGDesigns/TestingTBRPGDesigns.Build.cs`: public deps `GameplayAbilities`, `GameplayTags`, `GameplayTasks`, `EnhancedInput`; private deps `UMG`, `Slate`, `SlateCore`; removed template comments.
- `/Source/TestingTBRPGDesigns.Target.cs` and `/Source/TestingTBRPGDesignsEditor.Target.cs`: `IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8`.
- `/docs/systems/.gitkeep`, `/docs/learning/.gitkeep`, `/docs/decisions/.gitkeep`: new.
- `/docs/ASSET_INVENTORY.md`: new, with the Fab reinstall list (carried over from task 1).

## Design decisions
- **GAS modules are public dependencies.** Our public headers (e.g. a future `ASGCombatUnit.h`) will include `AbilitySystemInterface.h` and `GameplayTagContainer.h`. Any module that includes our headers would need them too, so they are public. Rejected: private (works only while nothing else includes our headers).
- **EnhancedInput is public** for the same reason: input action pointers will appear as `UPROPERTY`s in public headers.
- **UMG/Slate are private.** Widget base classes are only referenced from our .cpp files and from Blueprint subclasses, which don't go through C++ includes.
- **Niagara is not added yet.** It isn't needed until M3 (beast eruption). Adding modules only when they're used keeps the dependency list honest.
- **Include order set to 5.8.** UBT warned the project used the 5.6 include order. The project is new and has almost no code, so switching now costs nothing. Rejected: suppressing the notice, which only delays the switch to a time when there's more code to break.

## UE / GAS concepts used
- **Plugins vs modules:** a plugin is a package of one or more modules that the `.uproject` switches on. A module is a compiled unit (a DLL in the editor). Enabling the GAS plugin makes its modules *available*. `Build.cs` is where our module says it *links* against them.
- **Public vs private dependencies** in `Build.cs`, the same idea as public/private link dependencies in CMake.
- **Live Coding can't add modules or plugins.** Changes to `.uproject` or `Build.cs` need the editor closed and a full UBT build.

## Placeholders
None.

## Known issues / next steps
- `BattleCameraSwayModifier` still compiles unchanged. Whether to keep it is decided in task 3.
- Next: M0 task 3, asset inventory (pack contents and 5.8 load check) and the keep/delete list for the old work.
