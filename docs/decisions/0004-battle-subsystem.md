# 0004 · Battle start/end lives in a World Subsystem

**Date:** 2026-11-25 · **Status:** accepted (M1 stub; M2 builds the real battle on it) · System: [Battle Flow](../systems/Battle_Flow.md)

## Context
Battles run inside the exploration level (Bible, in-level arena). Encounters need one place to say "start a battle with me". The Bible's plan names an `ASGBattleManager`.

## Options considered
1. **GameMode** runs battles. Already one per level, but it becomes a grab-bag of rules, and per-map GameMode Blueprints are easy to diverge.
2. **Placed `ASGBattleManager` actor** in every level. Good for level-specific data (arena positions, cameras), but forgetting to place it breaks battles silently.
3. **`UWorldSubsystem`** created automatically per game world, plus (from M2) a placed **arena actor** for positions only.

## Decision
Option 3: `USGBattleSubsystem` owns start/end and flow. Level-specific *placement data* will live in an arena actor that the subsystem finds.

## Why
- Zero setup per level for the flow itself, and it's reachable from any actor (`GetWorld()->GetSubsystem<>()`).
- It separates the *rules* (subsystem, C++) from the *stage* (arena actor, placed and tuned by a designer).
- Its stable API (`StartBattle`, `IsInBattle`, `OnBattleStarted/Ended`) lets M2 replace the stub's internals without changing encounters.

## Consequences
- The Bible's `ASGBattleManager` name becomes the subsystem plus an arena actor. ARCHITECTURE is updated accordingly.
- Global tuning lives in `USGBattleSettings` (Project Settings), and per-content tuning in Data Assets.

## Revisit when
Battles move to a separate map (then a GameInstance Subsystem would carry state across the level change), or more than one battle can run at once.
