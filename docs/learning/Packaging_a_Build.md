# Packaging a build (how-to, not yet run for this project)

The M8 row of the plan lists "packaging a build" as the thing to learn. I did **not** package during M8, for two reasons:
- The project folder holds ~13 GB of marketplace packs on a disk that is low on space.
- A first cook compiles shaders for everything it references, which can take a long time.

These are the steps for when you want to try it.

## What packaging does
1. **Build:** compiles the C++ for the target platform and configuration (Development or Shipping).
2. **Cook:** converts the assets the game *references* into platform-ready form. It starts from the maps you list and follows references.
3. **Stage + package:** copies the executable and the cooked content (into `.pak` / IoStore containers) into a folder you can zip and hand to someone.

## Before the first package
- **Project Settings → Maps & Modes:**
  - **Game Default Map** = `L_SG_Dungeon01`.
  - **Game Instance / Default GameMode** = `BP_SGGameMode` (already set per level).
- **Project Settings → Packaging → List of maps to include:** add `L_SG_Dungeon01`, `L_SG_Stage_Normal` and `L_SG_Stage_Boss`. The stages are loaded by soft path (`LoadLevelInstanceBySoftObjectPtr`), so the cooker can't discover them by itself.
- **Assets loaded only through Project Settings soft references** (transition, HUD class): these are referenced from config and are usually found. If one is missing in the build, add its folder under **Additional Asset Directories to Cook**.
- **Shipping config:** `UE_LOG` and the debug settings stay compiled in for Development. Use **Development** for the first share.

## Run it
From the editor: **Platforms → Windows → Package Project**. Or from a terminal (editor closed):
```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun ^
  -project="<path>\TestingTBRPGDesigns.uproject" -platform=Win64 -clientconfig=Development ^
  -build -cook -stage -pak -archive -archivedirectory="<output folder>"
```

## Debugging a cooked build
- **A missing stage at battle start** ("stage … failed to load" in the log): add the stage maps to the list above.
- **Pink or grey materials:** a pack material that didn't cook (see `ASSET_INVENTORY`: Rampage's rock material fails on SM6; it isn't used).
- **Logs:** `<package>\TestingTBRPGDesigns\Saved\Logs\TestingTBRPGDesigns.log`.
