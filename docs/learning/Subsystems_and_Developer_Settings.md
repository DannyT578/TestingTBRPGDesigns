# Learning: Subsystems & Developer Settings

Used by: [Battle Flow](../systems/Battle_Flow.md). Decision: [0004](../decisions/0004-battle-subsystem.md).

## The concept in plain words
**Subsystems** are engine-managed singletons with a defined lifetime. You write a class, and UE creates exactly one instance per *scope*, with no placing or spawning:

| Base class | One instance per | Typical use |
| --- | --- | --- |
| `UEngineSubsystem` | engine (process) | tools, global services |
| `UGameInstanceSubsystem` | game session (survives level changes) | save system, progression, party data |
| `UWorldSubsystem` | world / level | per-level managers (our battle flow) |
| `ULocalPlayerSubsystem` | local player | per-player input (Enhanced Input itself is one) |

Access: `GetWorld()->GetSubsystem<USGBattleSubsystem>()`. Analogy: a DI container with scoped lifetimes (singleton / session / request).

**Developer Settings** (`UDeveloperSettings`) are a class whose `Config` properties automatically get a page in **Project Settings** and are saved to an `.ini` file. Read them anywhere with `GetDefault<USGBattleSettings>()`. Analogy: a typed `appsettings.json` with a generated settings UI.

## How this project uses it
- `USGBattleSubsystem` (World Subsystem): the one entry point for starting and ending battles. `DoesSupportWorldType` limits it to game worlds (PIE and packaged), so it never exists in the editor's own world.
- `USGBattleSettings`: the stub battle length. M2+ will move global battle tuning there (or into Data Assets when it's per-content).

## Why it was chosen here
- Battles happen **inside the exploration level** (Bible). A World Subsystem lives and dies with that level, needs no actor placed in every map, and is reachable from any actor in it.
- Values like the stub duration belong to no asset. Developer Settings keep the "no magic numbers" rule without inventing a config asset.

## Alternatives a UE developer would weigh
- **GameMode:** also one per level, but it collects unrelated rules, and Blueprint subclasses per map make it brittle.
- **Placed manager actor** (`ASGBattleManager` in the level): wins when it needs level-specific data such as positions and cameras. M2 will likely add an **arena actor** for exactly that, with the subsystem finding and driving it.
- **Static singletons in C++:** no lifetime management, and they break with PIE (multiple worlds at once). Avoid.
- **GameInstance Subsystem:** for state that must survive level changes (party, inventory, progression). Coming in M6.

## Questions to ask next time
1. What's the lifetime? Process, session, level or player → pick that subsystem type.
2. Does it need data placed in the level? Then use an actor, possibly found by a subsystem.
3. Is a value global and not owned by any content? → Developer Settings. Per content → Data Asset.

## Pitfalls and debugging
- World Subsystems exist in **every** world type unless you filter (editor preview worlds included). Override `DoesSupportWorldType` or `ShouldCreateSubsystem`.
- Don't hold hard pointers to actors in a subsystem. Use `TWeakObjectPtr` (done here) so unloaded actors aren't kept alive.
- Developer Settings with `DefaultConfig` write to `Config/Default*.ini`, which is committed to git. Without it they write to per-user `Saved/` config.
