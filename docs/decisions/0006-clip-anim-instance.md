# 0006 · Battle units play clips through a native anim instance, not single-node playback

**Date:** 2026-11-26 · **Status:** accepted · Systems: [Beast](../systems/Beast.md), [Battle Flow](../systems/Battle_Flow.md)

## Context
M2 played the minions' battle clips with single-node playback (`USkeletalMeshComponent::PlayAnimation`). It needs no Animation Blueprint, which matters because Paragon Minions ship without one.

M3's PIE log showed a problem, partly in M2's work too: **every hit-reaction clip in Paragon Minions and Paragon Rampage is an additive animation**. They store an offset ("lean back this much"), not a full pose. Single-node playback can't play additive clips. It logs `Setting an additive animation … is not allowed. This will not function correctly in cooked builds!` for every hit. Only the Stun and KnockUp clips are full-body.

## Options considered
1. **Use non-additive clips** (Stun, KnockUp, KnockBack) as hit reactions. No code, but they are 1.5–4 s long and look like being stunned, not like a flinch.
2. **An Animation Blueprint per skeleton** (idle state + slot + Apply Additive) and play montages. This is the standard way. But it means 5+ Anim Blueprints (one per minion skeleton, plus Rampage), each wired by hand, and our MCP tooling can't author anim graphs.
3. **One native C++ `UAnimInstance` (`USGClipAnimInstance`)** whose worker-thread proxy samples a base clip and adds an additive clip on top, the same thing the engine's single-node instance and "Apply Additive" node do internally.

## Decision
Option 3. `USGClipAnimInstance::InstallOn(Mesh)` replaces single-node playback for battle enemies (when their definition has no `AnimClass`) and for the beast.

## Why
- About 150 lines of C++, with no assets. It works on every skeleton, so new enemy types need no animation setup.
- Behaves like single-node playback for normal clips (loops, or one-shots that hold the last frame), and adds correct additive layering with a short blend in and out.
- It is a good learning example of the proxy pattern (`PreUpdate` copies game-thread requests, then `Update` and `Evaluate` run on a worker thread).

## Consequences
- Enemy definitions with an `AnimClass` (a real Anim Blueprint) skip it and keep their own graph.
- No montages, notifies or root motion through this path. **M5's reaction windows need AnimNotifyStates on montages**, which need an Anim Blueprint with a slot. M5 will probably add Anim Blueprints for the enemies that parry rhythms use, and this class stays the fallback.
- Free-roam encounters still use single-node playback (idle only, no additive clips).

## Revisit when
- M5 needs montage notifies (above). The likely end state: an Anim Blueprint per enemy family for montages, with this class for the simplest units and the beast.
