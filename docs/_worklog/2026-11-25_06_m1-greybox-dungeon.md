# 2026-11-25 · 06 · Greybox dungeon from Modular SciFi Station (M1 task 2)

## Task
Replace the template geometry in `L_SG_Dungeon01` with a greybox built from the Modular SciFi Station kit: a linear start room → corridor → room that will hold the first encounter (task 3) and serve as the in-level battle arena (M2).

## Result
Layout (X = forward, units in cm, floor top at z = 20, ceiling underside at z = 400):

```
 y=+800                                       ┌──────────────────────┐
 y=+600 ┌──────────────┐                      │                      │
        │  01 Start    │      02 Tunnel       │  03 Encounter room   │
        │  1200×1200   ├door══════════════door┤  1600×1600           │
        │  ▶ PlayerStart (400,0)              │  (enemy + arena,     │
 y=-600 └──────────────┘  x 1200 ─── 2800     │   task 3 / M2)       │
 y=-800                                       └──────────────────────┘
        x=0         x=1200              x=2800                  x=4400
```

- 149 actors in outliner folders `Greybox/01_StartRoom|02_Tunnel|03_EncounterRoom` (each with `Floor`, `Walls`, `Ceiling` subfolders), plus `Gameplay/PlayerStart`.
- One point light per room and one in the tunnel (the ceiling blocks the template's sun).
- PlayerStart moved to (400, 0) facing +X (toward the tunnel).
- Verified by the builder:
  - Line traces: floor at z = 20 everywhere, including inside the tunnel. Ceiling underside at z ≈ 401.
  - Both doorways are clear from z = 40 to z = 320, and from y = −100 to +100.
  - The only step is the tunnel's 28 cm lip (z 20 → 48), under the 45 cm default step height.
  - Screenshots from inside each room: walls, ceilings and doors render correctly.
  - PIE: the hero spawns at (400, 0) and rests at z ≈ 118 (= floor 20 + capsule half-height 96).
- **Not verified by the builder:** walking the whole route by hand (the MCP key tool can't hold keys). Owner playtest: Play → walk through the tunnel into the far room.

## Changed
- `/Game/_SG/Maps/L_SG_Dungeon01`: removed 54 template static-mesh actors (kept `SM_SkySphere`, lighting, sky, fog and post-process). Added the greybox, lights and doorway walls. Moved and re-foldered PlayerStart.
- No pack assets were modified (only placed).

## Design decisions
- **Grid of 400.** The kit's floors and walls are 400 cm modules with **corner pivots** (floor: x [0,400], y [−400,0], top at z = 20; wall: 50 thick on local X, 400 long on −Y, 400 tall). Every room size is a multiple of 400, so pieces snap without gaps.
- **Walls are one-sided, textured face on local +X.** The first build faced them outward and they were invisible from inside (screenshot check). Rebuilt with local +X pointing into each room. Rule recorded in the placement helper's comments.
- **Ceiling uses `SM_floor_400x400_01`, rolled 180°.** The `_02` floor variant is a see-through grate. Using it as a ceiling let the sky show through.
- **Flat floor tiles inside the tunnel.** `SM_tunnel_400_01`'s collision has no floor along the centre strip (traces fell straight through), so the hero would fall. A 400×400 floor tile in each segment gives a flat walkway at the room floor height. Its edges hide inside the curved tunnel walls.
- **Doorway walls instead of open gaps.** A 400×400 square gap around a round 416 cm tunnel leaves sky at the corners. Tried first: the `SM_tunnel_door_01` bulkhead frame, which still left corner gaps and has a 40 cm sill. Used instead: `SM_wall_door_400_a_01` in the gap, which fills the square and frames the tunnel.
- **Corridor = tunnel tubes, rooms = modular walls.** Tubes give a strong "buried lab" read for little work, and rooms give flat walls for the arena.
- **Encounter room is 1600×1600.** Large enough for the hero on one side, up to 3 enemies on the other, and camera room, ahead of M2's arena positions.

## UE concepts used
- Modular kits, pivots and grid snapping. Static mesh **simple vs complex collision** (why the tunnel floor had none). One-sided materials / backface culling.
- Line traces (`trace_world`) as a quick level-validation tool.
- Outliner folders for organisation. World Partition stores each placed actor as its own file (`__ExternalActors__`).

## Placeholders
- Template lighting (sun, sky, fog) still present. The dungeon lighting pass is M8.
- All walls use kit style "A". Mesoamerican dressing (Shrine props, glyph emissives) comes later.

## Owner playtest + revision (same day)
Owner feedback: *"as a play test this is amazing"*, plus three issues/requests, all addressed:
1. **Doorway walls invisible from inside the tunnel.** The one-sided doorway wall faced the room, so its back was see-through from the tunnel. Fix: a second `SM_wall_door_400_a_01` placed **back-to-back** on the tunnel side of every doorway (folders `Greybox/02_Tunnel/Doors`, `Greybox/04_Tunnel2/Doors`), offset 50 cm into the tunnel so the two never overlap (no z-fighting).
2. **Sky at room corners.** The owner spotted that `SM_wall_corner_a_01` is an **outside**-corner piece. Fix (owner's suggestion): all corner pieces turned 180° about their own centre so the piece's back faces the room. It fills the inside corner and looks right.
3. **A second encounter room**, so that room 03 tests the first touch-to-battle and the new room tests *the same free-roam enemy leading to a different battle formation*. Added:
   - Room 03's far wall now has a doorway (two 200 walls + doorway wall).
   - `Greybox/04_Tunnel2`: tunnel x [4400, 6000] with walkway floor, light and back-to-back doors.
   - `Greybox/05_EncounterRoom2`: 1600×1600 room x [6000, 7600], doorway on −X, solid +X, light.

Verified after the revision:
- Traces: floor at z = 20 at every room and tunnel midpoint, 48 at tunnel lips.
- All four doorways clear at z = 60, 160 and 280.
- Screenshots: inside corners, both tunnels in both directions, room 05.

One capture of tunnel 2 taken right after spawning showed open sky. A re-capture a moment later rendered correctly. It was a capture taken before the new meshes had loaded, not a level problem.

```
[01 Start] ─door─ [02 Tunnel] ─door─ [03 Encounter 1] ─door─ [04 Tunnel 2] ─door─ [05 Encounter 2]
 x 0–1200          1200–2800          2800–4400               4400–6000            6000–7600
```

## Known issues / next steps
- Room 05's far (+X) wall is solid. The dungeon continues from there in M8.
- Next: M1 task 3, a visible enemy (Siege Dusk minion) in room 03 whose touch switches the game into a battle-mode stub.
