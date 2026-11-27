# 0001 · Stay on UE 5.8.1 (don't revert to 5.7)

**Date:** 2026-11-25 · **Status:** accepted

## Context
The Bible fixes UE 5.8.1. The owner reported that most marketplace assets "don't seem to be compatible with UE 5.8" and offered to revert to 5.7. Four packs have no 5.8 build on Fab: Modular SciFi Station, Sci-Fi Shrine VOL 5, Stone Golem (5.7) and Dynamic Spline FX 2 (5.5).

The builder agent works in the editor through the `ModelContextProtocol` / `AllToolsets` plugins. Those exist in the UE 5.8 install and **not** in UE 5.7.

## Options considered
1. **Revert to 5.7.** Pack builds match, but the builder loses all editor access (no Blueprints, levels, widgets or PIE testing). It could only write C++ and instructions for the owner.
2. **Stay on 5.8, use stand-ins for incompatible packs.** Full editor access. Packs that truly fail get replaced.
3. **Build on 5.8, port content later.**

## Decision
Option 2: stay on 5.8.1.

## Why
- Editor access through MCP is what makes the builder workflow (build, PIE-test, report) possible at all.
- The feared incompatibility turned out not to exist. In M0 task 3, **733 assets across all 13 packs were loaded in 5.8.1 with 0 failures** (see [ASSET_INVENTORY](../ASSET_INVENTORY.md#ue-58-load-check)). UE loads assets saved by older engine versions. The earlier problem was most likely the Fab installer refusing packs with no 5.8 build.

## Consequences
- No stand-ins needed today.
- Assets from older-version packs are re-saved in 5.8 format if we modify them. That's fine, since we duplicate into `/Content/_SG/` before changing anything.

## Revisit when
A pack fails to load or render in 5.8, or a needed pack can't be installed into a 5.8 project at all. The workaround then: install it into a temporary 5.7 project and **Migrate** the folder into this one.
