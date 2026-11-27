# 2026-11-25 · 01 · Source control setup (M0 task 1)

## Task
Set up Git + Git LFS and a UE-appropriate `.gitignore` so every later task can be committed and diffed.

## Result
- Git LFS 3.7.1 was already installed and its filters registered; the baseline commit `9b2bea8` already had a minimal `.gitattributes`/`.gitignore`.
- `.gitattributes` now routes all Unreal and art binaries through LFS and marks source/config as text.
- `.gitignore` now excludes engine-generated folders, generated solution files, local tool files, and the 13 marketplace pack folders.
- A full `git add -A` stages 635 files (~250 MB): Config, Source, uproject, starter content (Characters, Input, LevelPrototyping, ThirdPerson), the old TurnBasedGameSystems work, maps and external actors.

How to check: `git status` shows no pack folders; `git check-attr filter -- Content/Maps/TurnBasedTestingMap.umap` prints `filter: lfs`.

## Changed
- `/.gitattributes`: added uexp, ubulk, obj, abc, glb, jpg/jpeg, tif, bmp, hdr, ogg, mp3, ttf, otf to LFS; text rules for cpp/h/cs/ini/md/json/uproject.
- `/.gitignore`: added `*.slnx`, `UpgradeLog*.htm`, `.claude/settings.local.json`, `install.cmd`, and every pack folder under `/Content`.

## Design decisions
- **Marketplace packs are not tracked.** They total ~13 GB with 26 GB free on C:. LFS keeps a second copy in `.git/lfs`, so tracking them would leave ~13 GB for builds. They are re-downloadable from Fab, and project rules forbid editing them in place, so their history would never change. Rejected: tracking everything in LFS (disk cost, no benefit).
  Consequence: a fresh clone must reinstall the packs (the list goes in `docs/ASSET_INVENTORY.md`). Anything we change gets duplicated into `/Content/_SG/` first, and that is tracked.
- **Starter content stays tracked** (Characters/Mannequins, LevelPrototyping, ThirdPerson): small, and the placeholder hero comes from it.
- **`.mcp.json` is tracked.** It only points at the local editor MCP server (`127.0.0.1:8000`), with no secrets.

## UE concepts used
- Unreal's generated folders (Binaries, Intermediate, Saved, DerivedDataCache) are rebuildable caches and never belong in source control.
- `.uasset`/`.umap` are binary and can't be merged, which is why they go through LFS.

## Placeholders
None.

## Known issues / next steps
- The owner commits (see the suggested message in chat).
- Next: M0 task 2, Gameplay Abilities plugin + GAS modules in Build.cs, compile check.
