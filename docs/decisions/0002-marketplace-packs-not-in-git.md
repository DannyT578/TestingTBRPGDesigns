# 0002 · Marketplace packs are not tracked in git

**Date:** 2026-11-25 · **Status:** accepted

## Context
The project uses Git + Git LFS. The 13 marketplace packs in `/Content` total about 13 GB, and drive C: had about 26 GB free. Git LFS stores a second copy of every tracked binary in `.git/lfs`. Project rules forbid editing pack folders in place.

## Options considered
1. **Track everything in LFS.** Full history, a clone has all content. Costs about 13 GB of extra disk and long first commits.
2. **Ignore pack folders, keep a reinstall list.** Track only our own work (Source, Config, docs, `/Content/_SG`, starter content).

## Decision
Option 2.

## Why
- Pack contents never change (we never edit them), so their history would be empty. LFS would just be a 13 GB backup of downloadable files.
- Disk space was tight enough that doubling 13 GB risked builds and DerivedDataCache.
- The packs are re-downloadable from the owner's Fab library at any time.

## Consequences
- A fresh clone needs the packs reinstalled into the right folders. The list with Fab URLs is in [ASSET_INVENTORY](../ASSET_INVENTORY.md#reinstall-list-packs-are-not-in-git).
- Every new pack must be added to `.gitignore` and to that list.
- Anything we modify from a pack must first be duplicated into `/Content/_SG/`, which is tracked.

## Revisit when
The project gets a remote (shared or backed-up repository) with plenty of LFS storage, or a pack gets removed from Fab.
