# System: Battle Flow

> **Status: M2 complete, beast added in M3** (2026-11-26). Stages, transition, turns, attacks, damage, win/lose and the greybox HUD all exist. Verified against the source on 2026-11-26. Related: [Encounters & Formations](Encounters_and_Formations.md) · [Exploration & Input](Exploration_and_Input.md) · [ARCHITECTURE](../ARCHITECTURE.md) · decisions [0004](../decisions/0004-battle-subsystem.md), [0005](../decisions/0005-battle-stages.md) · learning notes [Subsystems & Developer Settings](../learning/Subsystems_and_Developer_Settings.md), [GAS Guide](../learning/GAS_Guide.md)

## Purpose
Everything between touching an enemy and being back in exploration: the transition, the battle **stage**, the turn order, the hero's action menu, enemy turns, damage, death, victory and game over.

## Where it lives

| Piece | Kind | Path |
| --- | --- | --- |
| `USGBattleSubsystem` | C++ World Subsystem: flow + rules | `SG/Battle/SGBattleSubsystem.h/.cpp` |
| `ASGBattleArena` | Placed in each stage: hero/enemy/boss spots + `BattleCamera` | `SG/Battle/SGBattleArena.h/.cpp` |
| `USGBattleTransition` / `USGShatterTransition` | Cover/reveal effect (fade / E33 glass shatter) | `SG/Battle/` |
| `BP_SGTransition_Shatter`, `M_SG_TransitionShatter` | Shatter Blueprint + post-process material (HLSL Custom node) | `/Game/_SG/VFX/Transitions/` |
| `USGBattleCameraSwayModifier` | Owner's camera sway, added during battle | `SG/Battle/SGBattleCameraSwayModifier.h/.cpp` |
| `USGAttackAbility`, `USGDamageEffect`, `USGDamageExecution` | GAS attack / damage | `SG/Abilities/` |
| `SGTags` | Native gameplay tags (`Event.Action.Attack`, `Data.DamageMultiplier`, `Data.Critical`, `State.Dead`) | `SG/Core/SGGameplayTags.h/.cpp` |
| `USGBattleHUD` | Greybox UMG widget built in C++ | `SG/UI/SGBattleHUD.h/.cpp` |
| `USGBattleSettings` | Project Settings → Game → Shadowbound Gulf Battle | `SG/Core/SGBattleSettings.h/.cpp`, `Config/DefaultGame.ini` |
| Stage maps | Non–World Partition levels, local lights only | `/Game/_SG/Maps/Stages/L_SG_Stage_Normal`, `L_SG_Stage_Boss` |
| Battle input | `IA_Confirm`, `IA_Cancel`, `IA_Navigate`, `IMC_SG_Battle` | `/Game/_SG/Input/` |

## How it connects

```mermaid
sequenceDiagram
    participant Enc as ASGEncounter
    participant BS as USGBattleSubsystem
    participant TR as Transition
    participant ST as Stage level
    participant U as Combat units (ASC)
    participant HUD as USGBattleHUD
    Enc->>BS: StartBattle (on touch)
    BS->>TR: Cover (shatter)
    BS->>ST: LoadLevelInstance at StageLocation
    ST-->>BS: OnLevelShown
    BS->>U: hero to HeroSpot, spawn formation units, arena camera + sway
    BS->>TR: Reveal
    BS->>HUD: create
    BS->>U: beast AnchorToHero + Summon (first round after SummonSeconds)
    loop each round (Speed order)
        alt hero's turn
            HUD-->>BS: menu input (Attack -> target)
        else enemy's turn
            BS->>BS: think pause
        end
        BS->>U: gameplay event Event.Action.Attack (Target)
        U-->>BS: Health changed (damage, crit), AbilityEnded
    end
    alt all enemies down
        BS->>U: beast Dismiss (the victory hold waits for it)
        BS->>TR: Cover, hero back + healed, stage unloaded, encounter defeated, Reveal
    else hero down
        U->>U: beast sinks (hero PlayDeath)
        BS->>HUD: Game Over (Retry battle / Quit)
    end
```

- **Phases** (`ESGBattlePhase`, world view): `Idle → CoveringIn → LoadingStage → Fighting → CoveringOut → Idle`.
- **Turn states** (`ESGTurnState`, fight view): `AwaitingCommand`, `SelectingTarget`, `EnemyThinking`, `Acting`, `Victory`, `GameOver`.
- **Turn order:** each round, living units are sorted by Speed (StableSort: the hero wins ties, enemies keep formation order). Dead units are skipped.
- **An action** = a gameplay event `Event.Action.Attack` sent to the actor's ASC, with `Payload.Target`. It triggers `USGAttackAbility`:
  1. Start the presentation: minions play their attack clip; the hero stays put and gestures (it lunges only if it has no beast), and its beast leaps at the target and sets the timing ([Beast](Beast.md)).
  2. Wait the impact time, roll a crit from Luck, apply `USGDamageEffect` (SetByCaller multiplier and crit flag); the target flinches.
  3. Wait out the rest of the clip, then `EndAbility`.
- **The subsystem only listens:** Health-change delegates (for damage messages and deaths) and `AbilityEndedCallbacks` (the next turn starts after `TurnGapSeconds`).
- **Damage** (`USGDamageExecution`): `max(MinimumDamage, round((Attack − Defense × DefenseWeight) × (1 ± DamageVariance) × multiplier))`.
- **Death:** Health reaches 0, then `MarkDead` adds the loose tag `State.Dead` (which blocks abilities) and plays the death clip, holding the last frame.
- **Enemy clips** play through `USGClipAnimInstance` ([0006](../decisions/0006-clip-anim-instance.md)), so Paragon's additive hit reactions layer over the idle instead of failing.
- **Enemy attacks with a montage (M5)** go through the montage path instead: one hit per reaction window, the hero may parry each. See [Parry and Reactions](Parry_and_Reactions.md).
- **Perfect Defense (M5):** if `State.PerfectDefense` is on the hero when its turn starts, the subsystem removes it and sets `HeroBonusActions = 1`. `EndTurn` then puts the hero back at the front of the queue once (`[ Hero x2 ]` in the turn bar).
- **Reaction input** (`HandleReaction`) only counts while an enemy is thinking or acting; it is ignored on the hero's own turn.

## Data and tuning

| What | Where |
| --- | --- |
| Which stage a fight uses | Formation `Stage` field, else `DefaultStage` / `DefaultBossStage` (bosses) |
| Stage location, transition class, cover/reveal times | Project Settings → Stages / Transition |
| Damage formula, crits | Project Settings → Combat (`DefenseWeight` 0.5, `MinimumDamage` 1, `DamageVariance` 0.1, `CritChancePerLuck` 0.02, `CritMultiplier` 1.5) |
| Pacing | Project Settings → Turns (`EnemyThinkSeconds` 0.6, `TurnGapSeconds` 0.4, `VictoryHoldSeconds` 1.5, `bRestoreHeroAfterVictory`) |
| Auto-play the hero (testing) | Project Settings → Debug → `bDebugAutoBattle` |
| Enemy attack / hit / death clips, impact time | `DA_Enemy_*` → Battle |
| Hero lunge, impact / total time | `BP_SGHero` → Combat → Presentation (used only without a beast; the beast's leap timing wins while it's out) |
| Hero "go!" gesture | `BP_SGHero` → Beast → `CommandBeastAnim` / `CommandBeastPlayRate` |
| Beast summon / leap / look | `BP_SGBeast_Rougarou` (see [Beast](Beast.md)) |
| Shard size | `BP_SGTransition_Shatter` → ShardCount |
| Positions, camera framing | Drag the arrows / camera on `ARENA_Stage` in each stage map |

## Controls (battle)
Navigate: W/S, arrows, left stick. Confirm: Space, Enter, gamepad A. Cancel: Backspace, Esc, gamepad B.
Attack → Left/Right picks the target (gold chevron over it) → Confirm → **hold Confirm, release when the rings meet** ([Aim Ring](Aim_Ring.md)). Cancel before pressing goes back to target choice. **Wait** (last entry) passes the turn: no ability runs; the message "Hero waits" shows and the turn ends after `EnemyThinkSeconds`. Useful for testing defeat and Retry. Beast Skill, Spirit Special and Item show as *(locked)*. *(Since M6, Beast Skill and Spirit Special work. Since 2026-11-30 the menu is Attack, Beast Skill, Spirit Special, **Gear**, Item, Wait. Gear changes an accessory at the cost of turns: see [Menus, Gear & Settings](Menus_Gear_and_Settings.md).)*
Enemy turns: **Parry = F / gamepad RB**, pressed while the enemy's blow is coming ([Parry & Reactions](Parry_and_Reactions.md)). A press too early locks Parry out for 0.35 s.
In the editor, **Esc stops Play-In-Editor**, so cancel with Backspace or B there.

## Extending it
- **New action:** a `UGameplayAbility` with an `AbilityTrigger` on its own event tag, granted through `DefaultAbilities`, plus a menu entry in `ActionLabels` that sends that event.
- **New stage:** duplicate a stage map, keep only local lights, place one `ASGBattleArena`, and reference the map from a formation.
- **New transition look:** a Blueprint subclass of `USGBattleTransition` overriding Cover/Reveal, set in Project Settings.
- **Aim ring (M4, built):** runs between the hero's target confirm and the Attack event (`TurnState::Aiming`). See [Aim Ring](Aim_Ring.md).

## Gotchas
- Stages must not contain a sun, sky atmosphere, sky light, fog or clouds; the exploration level provides those.
- Exploration actors must not be spatially loaded (decision 0005), or the dungeon can stream out while the hero is at the stage.
- Light intensity units are **candelas** (default 8). 20,000 cd turns a stage pure white in PIE, and editor-world captures hide it.
- Retry and Quit are implemented but **not yet tested by the builder** (simulated key presses don't reach the PIE game; see the work log).
