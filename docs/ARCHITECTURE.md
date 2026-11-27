# Architecture

> **Status: M3 complete (2026-11-26).** ✅ = built and tested; ⏳ = planned (milestone). Each built box links to its [system page](systems/).

## Systems at a glance

```mermaid
flowchart TB
    subgraph Exploration["Exploration level (L_SG_Dungeon01) ✅"]
        PC["ASGPlayerController ✅<br/>play modes + input contexts<br/>battle menu input"]
        Hero["ASGHeroCharacter ✅<br/>movement + stats + attack"]
        Enc["ASGEncounter ✅<br/>visible enemy, touch trigger"]
    end

    subgraph Data["Data ✅"]
        ED["DA_Enemy_* ✅<br/>visuals, stats, battle clips"]
        FO["DA_Formation_* ✅<br/>slots + levels + stage"]
        SET["USGBattleSettings ✅<br/>Project Settings"]
    end

    subgraph Battle["Battle (USGBattleSubsystem) ✅"]
        BS["Flow + turns ✅<br/>cover, stage, rounds, win/lose"]
        TR["Transition ✅<br/>E33-style shatter"]
        subgraph Stage["Stage level (streamed) ✅"]
            Arena["ASGBattleArena ✅<br/>spots + camera"]
        end
        Units["Combat units ✅<br/>hero + ASGEnemyUnit<br/>ASC + USGAttributeSet"]
        GAS["GAS ✅<br/>USGAttackAbility · USGDamageEffect<br/>USGDamageExecution · SGTags"]
        HUD["USGBattleHUD ✅<br/>turn order · HP/SR · menu"]
        Beast["ASGBeastActor ✅<br/>rise/sink, shadow blend,<br/>shadow link, leap, flinch"]
        Aim["USGAimRing ✅<br/>DA_SG_AimRing_Basic<br/>hitstop + shake"]
        React["Reactions ✅<br/>window notifies · USGReactionComponent<br/>parry handler · Perfect Defense"]
    end

    PC --> Hero
    Hero -. overlap .-> Enc
    Enc -- StartBattle --> BS
    Enc -- appearance --> ED
    Enc -- formation --> FO
    FO -- slots --> ED
    BS -- cover / reveal --> TR
    BS -- streams + stages in --> Arena
    BS -- spawns from formation --> Units
    BS -- Event.Action.Attack --> GAS
    GAS -- damage --> Units
    Units -- Health / ability ended --> BS
    BS -- updates --> HUD
    PC -- confirm / cancel / navigate --> BS
    SET -.-> BS
    BS -- summon / dismiss --> Beast
    Units -- hero forwards attack / hit / down --> Beast
    GAS -.-> Aim
    Units -.-> React
```

Solid arrows exist today. Dotted arrows are planned.

## Responsibilities (one line each)

| System | Status | Owns | Does NOT own |
| --- | --- | --- | --- |
| [Exploration & Input](systems/Exploration_and_Input.md) | ✅ M1 | Movement, camera, which controls exist per play mode | Battle rules |
| [Encounters & Formations](systems/Encounters_and_Formations.md) | ✅ M1–M2 | Enemy types (+ battle clips, stats), who you fight (levels, stage), what you touch | Running the battle |
| [Battle Flow](systems/Battle_Flow.md) | ✅ M2 | Transition, stage streaming, staging, turns, menu, win/lose, HUD updates, running the aim ring | Damage math (GAS), grading rules |
| `ASGBattleArena` | ✅ M2 | Per-stage positions and camera | Rules |
| Combat units | ✅ M2 | One ASC + attributes each, granted abilities, attack/hit/death presentation | When they act |
| GAS (`USGAttackAbility`, damage effect/execution) | ✅ M2 | What an attack does to stats and tags | Turn order |
| [Beast](systems/Beast.md) (`ASGBeastActor`) | ✅ M3 | Summon/dismiss, shadow blend, pools, shadow link, joining attacks, flinching | Any stats, ASC or turn |
| `USGClipAnimInstance` | ✅ M3, M5 | Clip playback + additive layering for battle units without an Anim Blueprint ([0006](decisions/0006-clip-anim-instance.md)), plus one montage slot (`DefaultSlot`) so montages and their notifies work (M5) | Locomotion, blend spaces |
| [Aim Ring](systems/Aim_Ring.md) | ✅ M4 | Hold/release grading (Perfect/Good/Miss), tuning data, hit feel (hitstop + shake); result rides on the attack event ([0007](decisions/0007-aim-ring-before-ability.md)) | Applying damage, input binding |
| [Reactions](systems/Parry_and_Reactions.md) | ✅ M5 | Windows from AnimNotifyStates (via GameplayEvents), per-type handlers (parry), Perfect Defense, Spirit gains ([0008](decisions/0008-reaction-windows-on-montages.md)) | Enemy AI, the damage formula, turn order |

## Key rules baked into the design
- **One ASC per combat unit.** Hero and beast share the hero's ASC. Enemies each have their own.
- **C++ defines what is possible. Blueprint/data decides what happens.**
- **No magic numbers:** tunables live in Data Assets, Developer Settings, GEs, or `EditDefaultsOnly` properties.
- **Play modes swap input context sets** (controller), so bodies never check the mode.
- **What you see ≠ what you fight:** encounters reference a formation independently of their look ([0003](decisions/0003-enemy-formation-encounter-split.md)).
- **Battle rules in a World Subsystem, battle placement in an arena actor** ([0004](decisions/0004-battle-subsystem.md)).
- **Battles happen on streamed stage levels behind a transition; the exploration level never unloads** ([0005](decisions/0005-battle-stages.md)).
- **Actions are abilities triggered by gameplay events; the battle flow only listens** (Health changes, ability ended).
- **The beast is presentation only:** the hero owns it and forwards what it should react to; the battle flow only summons and dismisses it.
- **Reaction types are open for extension:** new type = new `Reaction.*` tag + new handler class.

## Owner's code
- `USGBattleCameraSwayModifier` (`SG/Battle/SGBattleCameraSwayModifier.h/.cpp`): the owner's camera-sway modifier, renamed in M2 task 1 with logic unchanged. Added to the camera during every battle.
