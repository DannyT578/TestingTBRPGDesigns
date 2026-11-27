# 2026-11-27 · 19 · M7 enemy variants, rhythms and the multi-phase boss

## Task
M7 scope:
- 3 Minion variants as enemy definitions with Mesoamerican material reskins
- Distinct attack rhythms
- A multi-phase boss

Done when each enemy has its own parry rhythm, and the boss has a longer combo and a phase change.

## Result (builder-verified in PIE, with auto battle on, parry chance 60%)
- **Boss test fight** (on the encounter's PIE copy only; the level is unchanged): 2 Jade Lancers (Lv2) + Xolotl Engine (Lv1) on `L_SG_Stage_Boss`, hero Lv1.
  - Lancers used **Feinting Thrust** (3 hits, the slowed finisher). The boss used **Serpent Combo** and **Obsidian Cascade** (4 hits).
  - **"SGEnemyUnit_2 enters phase 2 (50% HP)"** at 235/520 HP. From the next turn the boss used **Frenzied Fury** (5 hits), and with +4 SPD it acted before the hero.
  - **Spirit Howl** (the heal, not exercised in M6) restored 79 HP (35% of 225).
  - Won in round 14. **+168 XP: Lv1 → Lv3 in one go, 4 skills learned.**
  - No LogSG warnings. C++ built clean.
- **Earlier runs:** the Siege/Ranged/Melee/Super attacks all still work. The new display names show in the HUD ("Jade Lancer Lv2").
- **Not verified yet:**
  - **The look of the reskins up close.** At battle-camera distance the minions read dark; there's no close-up capture.
  - **The phase-2 red material** on screen.
  - **The Shadow Guard buff** (needs a Lv2 hero in a fight; covered by the M8 playthrough).
  - **Obsidian Slinger's Twin Volley and the Bulwark's Shield Slam,** in this session's logs; the rolls didn't come up.

## Changed
- **C++:**
  - `FSGEnemyAttack`, `FSGBossPhase`; `USGEnemyDefinition.Attacks/Phases/MaterialOverrides`.
  - `ApplyToMesh` applies the reskin.
  - `ASGEnemyUnit::ChooseAttack/TryEnterNextPhase/IsBoss`.
  - Subsystem: picks the attack in `EnemyAct` (message shows the attack name), checks for a phase change after each hit on an enemy (announcement, "IT AWAKENS" pop-up, shake).
  - Auto battle: heal under 60% HP; buff when none is active.
- **Commandlet:** per-clip play rate (`FComboHit::PlayRate`), 5 new combo montages, combos without an enemy assignment, and a fixed window log line.
- **Content:**
  - 6 material instances (`/Game/_SG/Enemies/Materials`).
  - 5 montages.
  - The 4 minion definitions renamed and reskinned, with attack lists.
  - New `DA_Enemy_Boss_XolotlEngine`; `DA_Formation_BossTest.Boss` set to it.
- **Docs:** [Enemies and Boss](../systems/Enemies_and_Boss.md), QUESTIONS Q2 (builder decision), README.

## Design decisions
- **Variants are the existing definitions, re-identified** (display name, reskin, attacks). Renaming the asset files would only churn references.
- **Rhythm comes from the clips' play rate and their order,** not new animation: a slowed clip is a feint, a sped-up run is a flurry.
- **Boss phases are data** (threshold, attack list, materials, stat bonus, announcement). The stat bonus is an infinite GE on the boss.
- **Q2, builder decision:** Melee = Jade Lancer, Ranged = Obsidian Slinger, Siege = Gilded Bulwark, and the boss is the Super minion scaled ×1.35 (Prime Helix stays available).

## UE concepts used
- Material instances of a third-party master material (parameter discovery)
- `SetMaterial` per slot
- Montage segment `AnimPlayRate`
- Weighted random choice
- Infinite GEs as permanent stat changes

## Mistakes fixed
- The commandlet's log printed window ends **without the play rate** (the windows themselves were right). The line is fixed.
- `TryEnterNextPhase`'s announcement timer captured a raw enemy pointer. It now uses a weak pointer.

## Placeholders
- The reskins are tint and glow only; there are no glyph textures.
- No dedicated boss roar (the Super minion has none).
- The boss test formation (2 Lancers + boss) is the M8 boss room's starting point.

## Next
**M8** slice assembly.
