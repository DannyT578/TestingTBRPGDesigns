# 0003 · Split enemy type, battle formation and free-roam encounter

**Date:** 2026-11-25 · **Status:** accepted · System: [Encounters & Formations](../systems/Encounters_and_Formations.md)

## Context
The Bible says touching a visible enemy starts a battle, with up to 8 enemies + a boss. The owner added (2026-11-25): there's a **list of battle formations** (which enemies spawn, at what level), each tied to a free-roam enemy, and **the same free-roam model can lead to entirely different formations**. Respawning comes later (QUESTIONS Q5).

## Options considered
1. **One "enemy" asset that is both the visible enemy and the battle.** Simplest, but every Siege minion would always mean the same fight. It contradicts the owner's design.
2. **Encounter Blueprint per fight** (a `BP_Encounter_Ambush` subclass with hard-coded enemies). Works, but a new fight means a new class, and formations can't be reused.
3. **Three data concepts:** enemy **type** (`USGEnemyDefinition`), **formation** (`USGBattleFormation`: slots of type + level + arena slot + optional boss), and **encounter** (`ASGEncounter`: placed actor with independent appearance and formation fields).

## Decision
Option 3.

## Why
- It matches the owner's design one-to-one: appearance and formation are separate fields.
- New fights are pure data (no code, no new classes), and formations are reusable across encounters.
- Enemy types stay single-source: stats and abilities added in M2 apply everywhere a type is used.

## Consequences
- A designer must set two fields per placed enemy (look + formation).
- Formations validate themselves on save (≤ 8 regular enemies, unique arena slots…).
- Respawn and "random formation from a list" can be added on the encounter later without touching types or formations.

## Revisit when
Q5 (respawning) is answered, or encounters need weighted random formations, patrols, or level-scaling rules.
