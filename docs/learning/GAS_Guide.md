# Gameplay Ability System (GAS): a guide for this project

> **Status:** written in M0, before any GAS code exists. Sections about *this game* describe the **planned** design from the [Project Bible](../README.md#the-project-bible) and the [architecture](../ARCHITECTURE.md). As each system is built, the matching section gets links to the real classes, and anything that changed is corrected.
> Engine facts were checked against the UE 5.8.1 engine source (`Engine/Plugins/Runtime/GameplayAbilities/Source`). Anything not checked there is marked *(unverified)*.

Related: [GLOSSARY](../GLOSSARY.md) · [ARCHITECTURE](../ARCHITECTURE.md) · work log [M0.2 GAS setup](../_worklog/2026-11-25_02_cpp-gas-setup.md)

---

## 1. What GAS is, and the problem it was built for

GAS is an Epic plugin (`GameplayAbilities`) that gives you a framework for **actions, stats and status effects described as data**, instead of hand-written `if` chains in character code.

It came out of Epic's own games (Paragon, then Fortnite). The problem it solves:

- Dozens of heroes, each with several abilities.
- Hundreds of buffs, debuffs, costs and cooldowns that **stack, expire and interact** ("stunned units can't cast", "this shield absorbs fire damage only").
- Designers who need to tune and create all of that **without a programmer**.
- **Multiplayer**: every one of those things must be predicted on the client and corrected by the server.

As a software engineer, think of it as **an entity-component-style rules engine with an event bus and a tag-based state store**. Some of it will look over-engineered for a single-player game. Most of that is the networking layer (section 6).

## 2. The pieces and how they fit

| Piece | What it is | Software analogy |
| --- | --- | --- |
| **AbilitySystemComponent (ASC)** | The component on an actor that owns everything below. All GAS calls go through it. | The "rules engine" instance for one entity |
| **AttributeSet** | A C++ class of float stats (`Health`, `Attack`…). Each is an `FGameplayAttributeData` with a **base** and a **current** value. | A typed struct of numbers with change hooks |
| **GameplayAbility (GA)** | One action: activate → do things over time → end. Can have costs, cooldowns and tag requirements. | A command object / coroutine |
| **GameplayEffect (GE)** | A **data asset** that changes attributes and/or tags. The only sanctioned way to modify attributes. | A declarative patch / transaction |
| **GameplayTag** | A hierarchical name like `State.Stunned` or `Reaction.Window.Parry`, registered project-wide. | An interned enum that supports "is-a" checks (`State.*`) |
| **GameplayCue** | A cosmetic reaction (VFX/SFX) triggered by tag, e.g. `GameplayCue.Hit.Heavy`. Never changes gameplay. | A presentation-layer event handler |
| **GameplayEvent** | A tag plus a payload struct sent to an ASC. Abilities can wait for, or be triggered by, events. | A message on an event bus |
| **AbilityTask** | An async helper inside an ability: `PlayMontageAndWait`, `WaitGameplayEvent`, `WaitDelay`, `WaitInputPress`, `WaitTargetData`… | An `await`-able promise |

### GameplayEffects in a little more detail
- **Duration policy** (`EGameplayEffectDurationType`, verified in 5.8): `Instant` (permanently changes the *base* value: damage, healing), `HasDuration` (changes the *current* value for N seconds or turns, then reverts: a temporary buff), `Infinite` (until removed: equipment, auras).
- **Modifiers:** simple math on one attribute (Add / Multiply / Override), with magnitudes from a constant, a curve table, or a **SetByCaller** value that code fills in at runtime (e.g. "damage = whatever the aim ring graded").
- **Executions** (`UGameplayEffectExecutionCalculation`): a C++ class for formulas that read several attributes, e.g. `Damage = Attack × Multiplier − Defense`.
- **GE Components** (UE 5.3+, verified in 5.8): behaviour is composed from components such as `TargetTagsGameplayEffectComponent` (grant tags), `ImmunityGameplayEffectComponent`, `ChanceToApplyGameplayEffectComponent`, `AbilitiesGameplayEffectComponent` (grant abilities while active). Older tutorials set these as flat GE properties instead.

### How they interact

```mermaid
flowchart LR
    Input([Player input / AI / battle manager]) -->|TryActivateAbility| GA
    subgraph ASC[AbilitySystemComponent on a combat unit]
        GA[GameplayAbility]
        AS[(AttributeSet<br/>HP, Attack, Speed, Spirit)]
        Tags[(Owned GameplayTags<br/>State.*, Reaction.*)]
        ActiveGE[(Active GameplayEffects)]
    end
    GA -->|runs| Task[AbilityTasks<br/>PlayMontageAndWait<br/>WaitGameplayEvent]
    Task -->|montage / notify| Event([GameplayEvent])
    Event --> GA
    GA -->|ApplyGameplayEffectToTarget| GE[GameplayEffect asset]
    GE -->|modifiers / executions| AS
    GE -->|grants / removes| Tags
    GE -->|lives in| ActiveGE
    GE -->|triggers| Cue[GameplayCue<br/>VFX / SFX only]
    Tags -->|gate| GA
```

Read it as: something asks the ASC to activate an **ability**. The ability runs **tasks** (e.g. play a montage, wait for an event). At the right moment it applies a **GameplayEffect** to a target. The effect changes **attributes** and **tags** and fires **cues** for feedback. Tags in turn decide which abilities may activate.

## 3. How THIS game maps onto GAS (planned)

The core rule from the Bible: **hero and beast are one combat unit**, so they share **one ASC**. That ASC lives on the hero (`ASGCombatUnit` → `ASGHeroCharacter`). The beast (`ASGBeastActor`) has **no ASC and no stats**. It only listens to the hero's abilities and battle events and plays animations. A hit "on either" is a GE applied to the hero's ASC.

| Mechanic | GAS pieces used | Notes |
| --- | --- | --- |
| Shared hero + beast stats | 1 ASC on the hero + `USGAttributeSet` (HP, MaxHP, Attack, Defense, Speed, Luck, Spirit, MaxSpirit) | Beast reads values from the hero for UI/animation only. "Spirit" is the owner's **Spirit Reserve (SR)** |
| Crits (planned) | `Luck` read inside `USGDamageExecution` → crit chance and multiplier from data | Luck also feeds rare-item steal chance (see below) |
| Stealing (planned, not in M0–M5) | A steal ability. Success chance from `Speed` + RNG, rare-item chance from `Luck`. Loot tables in `DA_EnemyDefinition` | Owner answer A8 in [QUESTIONS](../QUESTIONS.md). Design still open (Q4) |
| Plain attack with aim ring | `GA_Attack` waits for an aim-ring result event, then applies `GE_Damage` with a **SetByCaller** multiplier | Ring timing itself is outside GAS (section 4). Only the *grade* enters GAS |
| Damage formula | `USGDamageExecution` (an Execution Calculation) | `Attack × gradeMultiplier − Defense`, every term tunable |
| Enemy attack (M5, as built) | The shared `USGAttackAbility` plays the enemy's `AttackMontage` with `PlayMontageAndWait` and listens with `WaitGameplayEvent(Event.Reaction)` | One activation = the whole combo. Each window is one hit with its own `HitId` and `DamageScale` |
| Reaction (parry) window (as built) | `USGReactionWindowNotifyState` sends `Event.Reaction.WindowOpen/Close` to the attacker's ASC (payload `OptionalObject` = the notify). The ability forwards them to the target's `USGReactionComponent` | Planned as a loose `Reaction.Window.*` tag; changed to events because a window needs data (hit id, damage share), not just "open". New types are still new `Reaction.*` tags + handler classes ([0008](../decisions/0008-reaction-windows-on-montages.md)) |
| Parry negates damage (as built) | On window close the parry handler returns "negated", and the ability simply doesn't apply the damage GE for that hit | Per-hit control, no immunity GE |
| Perfect Defense → double turn (as built) | Every hit defended → the reaction component sets the **loose** tag `State.PerfectDefense`. The battle flow removes it at the hero's next turn and gives one extra action | A loose tag (not a GE) because the battle flow owns its whole life. It becomes a GE if effects start reacting to it |
| Spirit meter (as built) | `Spirit` attribute + `USGSpiritGainEffect` (instant **modifier**, `Spirit += SetByCaller(Data.SpiritGain)`) | One GE for every gain. The amounts live on the parry handler / reaction component (+10 per parry, +20 Perfect Defense) |
| Spirit costs (as built, M6) | `USGSkillAbility` overrides `CheckCost`/`ApplyCost` and reads `SpiritCost` from the skill asset; spending = `USGSpiritGainEffect` with a negative amount | GAS still refuses an unaffordable skill on its own. Planned as one Cost GE per price; changed so the price is one number in the skill asset ([0009](../decisions/0009-data-driven-skills.md)) |
| Beast Skill branches (as built) | One `USGSkillAbility` **spec per learned skill**, with the `USGSkillDefinition` as the spec's `SourceObject`; run with `TriggerAbilityFromGameplayEvent(SpecHandle)` | The menu reads the category from the skill asset. Planned as one `GA_` per skill; changed to data assets (0009) |
| Level-up unlocks (as built) | `DA_SG_HeroProgression`: XP table + skill list (each skill has `UnlockLevel`); the hero calls `GiveAbility` on level-up | — |
| Turn-limited buffs (M6) | Infinite `USGBuff*Effect` (SetByCaller amount), removed by the battle after N of the owner's turns | GE durations are seconds; turns are counted outside GAS |
| Accessories (M6) | Infinite `USGAccessoryEffect` (six SetByCaller stat modifiers) per equipped accessory; unequip = remove it | Beast accessories also apply to the hero's ASC (shared stats) |
| Accessories (hero and beast slots) | Each accessory = an **Infinite GE** (stat modifiers, granted tags/abilities) + an optional socket mesh | Equip = apply GE, unequip = remove it. Beast accessories still modify the *shared* ASC |
| Status effects (later) | Duration GEs granting `State.*` tags | Durations in **turns** need custom handling (section 4) |
| Hit feedback | GameplayCues (`GameplayCue.Hit.*`) | Cosmetic, so it never affects rules |

### Built so far (updated M2 task 1)
- `ASGCombatUnit` (`SG/Characters/SGCombatUnit.h/.cpp`) implements `IAbilitySystemInterface`. It creates its ASC and `USGAttributeSet` in the constructor and calls `InitAbilityActorInfo(this, this)` in `BeginPlay`. The attribute set is a default subobject, which is how the ASC discovers and registers it automatically.
- `USGAttributeSet` (`SG/Abilities/SGAttributeSet.h/.cpp`): 8 attributes with `ATTRIBUTE_ACCESSORS_BASIC`. It clamps current values in `PreAttributeChange` (Health/Spirit to [0, max], other stats ≥ 0) and base values in `PostGameplayEffectExecute`.
- **Initialization** uses `SetNumericAttributeBase` from authored `FSGUnitStats` (level-1 + growth × (level − 1)). That's a deliberate exception to "only GEs change attributes", since there is nothing to stack or undo at spawn. The textbook alternative, an instant `GE_InitStats` with SetByCaller magnitudes, gives the same result with more assets.
- Verified in PIE: the hero starts at HP 120/120, ATK 20, DEF 10, SPD 12, LCK 5, SR 0/100. Inspect it live with `showdebug abilitysystem`.
- Config: `GameplayCueNotifyPaths=/Game/_SG` in `DefaultGame.ini`. Without it GAS scans all of `/Game` for cue assets (it logs a warning).

### Built so far (updated M2 tasks 3–5)
- **Attack ability** `USGAttackAbility` (`SG/Abilities/`):
  - InstancedPerActor; triggered by the gameplay event `Event.Action.Attack` (payload `Target`); blocked by `State.Dead`.
  - Sequence: `WaitDelay(impact)` → roll the crit from the attacker's Luck → `MakeOutgoingGameplayEffectSpec(USGDamageEffect)` with SetByCaller `Data.DamageMultiplier` and `Data.Critical` → apply to the target → `WaitDelay(rest)` → `EndAbility`.
- **Damage:** `USGDamageEffect` (instant, C++ GE) runs `USGDamageExecution`. It captures Attack (source, snapshot) and Defense (target, live) and outputs a negative Health modifier.
- **Granting:** `ASGCombatUnit::DefaultAbilities` is given in `BeginPlay`.
- **Tags:** native (`SG/Core/SGGameplayTags`).
- **Battle flow listens, never pushes stats:** Health change delegate + `AbilityEndedCallbacks`.
- **Verified in PIE:** damage numbers match the formula, crits ×1.5, deaths add `State.Dead`, win and loss both reached.

### Built so far (updated M3)
- **The beast stays outside GAS, as designed.** `ASGBeastActor` has no ASC. The same `USGAttackAbility` runs on the hero's ASC. Its presentation hook (`BeginAttackPresentation`) is where the hero asks the beast to `JoinAttack`, and the beast's leap time becomes the ability's impact delay. GAS decides *what happens*; the beast only decides *how it looks*.
- A hit on the unit is still one GE on the hero's ASC. The hero's `PlayHitReaction` hook forwards it to the beast's flinch, and `PlayDeath` makes the beast sink.

## 4. What stays OUTSIDE GAS here, and why

| System | Why not GAS | What we use instead |
| --- | --- | --- |
| **Turn queue and battle flow** (whose turn, start/end of battle, win/lose) | GAS has no concept of turns. Its durations are in seconds. Battle flow is a deterministic state machine that's easier to read as code | `ASGBattleManager` plus a C++ turn queue (Speed-sorted), broadcasting delegates. It *asks* the ASC to activate abilities |
| **Aim-ring input timing** | Needs frame-exact input sampling and UI animation. GAS's input binding is built for "press to activate", not graded timing | A C++ grader (pure function: time → Perfect/Good/Miss) plus a UMG widget. The result enters GAS as a GameplayEvent payload / SetByCaller |
| **Parry input sampling** | Same frame-exact need | `IA_Parry` (Started) → battle subsystem → `USGReactionComponent::HandleReactionInput`, which checks its list of open windows (M5) |
| **Turn-based durations** ("lasts 3 turns") | GE durations are real-time | Infinite GEs removed by the battle manager after N turns *(planned; revisit when status effects arrive)* |
| **UI** | GAS isn't a UI system | UMG widgets that **listen** to attribute-change delegates and tag events |
| **Enemy decision-making** | GAS executes actions, it doesn't choose them | A simple weighted choice in `DA_EnemyDefinition` for M2/M7, with State Tree as an option later |

The rule of thumb used here: **GAS owns "what an action does to stats and states". Our own code owns "when things happen" and "how input feels".**

## 5. The thought process: when GAS pays off and when it doesn't

**GAS pays off when you have:**
- Many abilities that share patterns (cost, cooldown, target, effect).
- Buffs and debuffs that **stack, expire, and block each other** (tag rules do this for free).
- Designers who should build content in data, not code.
- Multiplayer with client prediction (GAS's original reason to exist).
- Long-lived projects where new mechanics keep arriving.

**GAS is the wrong tool when you have:**
- A handful of fixed actions with simple, deterministic rules.
- A short prototype or game jam: the setup cost dominates.
- Rules that are mostly *sequencing* (puzzle logic, dialogue, turn order), not stat math.

**Alternatives a UE developer weighs:**
- **Plain `UActorComponent`s + structs:** a `UStatsComponent` with a `TMap<FName, float>` and a few functions. Wins for small, fixed rule sets: no boilerplate, obvious debugging.
- **State machines / State Tree:** for flow and AI decisions ("idle → choose attack → wind up → strike"). State Tree (enabled in this project) shines for AI and battle-phase logic. It complements GAS rather than replacing it.
- **DataTables / DataAssets alone:** content-as-data without the runtime machinery. Fine when effects are simple "add X to stat Y".
- **Event/message systems** (e.g. `GameplayMessageSubsystem` from Lyra, or plain multicast delegates): for decoupled notifications without GAS's ability lifecycle.

**Why GAS here anyway:** the slice is small, but the *design* isn't. Shared stats, Spirit costs, three skill branches, level unlocks, hero *and* beast accessories, Perfect Defense states, and future reaction types are exactly the stacking, data-driven, tag-gated problem GAS solves. The owner also wants to learn the production-standard tool.

**Checklist for a new project:**
1. Will I have more than ~10 abilities or effects that modify stats? → lean GAS.
2. Do effects stack, expire, or block each other? → GAS (tags + GE stacking).
3. Is it multiplayer with fast actions? → strongly GAS.
4. Is the core loop mostly sequencing or puzzle logic? → state machine / State Tree first, GAS maybe never.
5. Is it a prototype I might throw away? → plain components, migrate later if it sticks.
6. Will non-programmers author content? → GAS or a strong DataAsset layer.

## 6. What GAS costs you

- **C++ setup is mandatory.** AttributeSets must be C++. The ASC must be created and initialized (`InitAbilityActorInfo`) in C++. Blueprint-only GAS is limited.
- **Boilerplate:** attribute accessor macros (`ATTRIBUTE_ACCESSORS_BASIC` in 5.8's `AttributeSet.h`), `IAbilitySystemInterface`, tag registration, ability granting.
- **Learning curve:** specs vs definitions (`FGameplayAbilitySpec`, `FGameplayEffectSpec`), base vs current values, instancing policies, why `PreAttributeChange` clamps current values while `PostGameplayEffectExecute` reacts to base-value changes.
- **Networking features we won't use:** prediction keys, replication modes (`Full` / `Mixed` / `Minimal`), `NetExecutionPolicy`, simulated proxies. They're still in the API surface and in most tutorials. This is single-player, so we leave defaults and ignore prediction.
- **Debugging is indirect:** a stat changed "somewhere" means reading active GEs, not following a call stack (section 7).
- **Good news in 5.8:** `UAbilitySystemGlobals::InitGlobalData()` is called automatically when the globals are first created (verified in `GameplayAbilitiesModule.cpp`). Older tutorials tell you to call it yourself in your AssetManager. That's no longer necessary.

## 7. Debugging GAS

All verified against 5.8 source unless marked.

- **`showdebug abilitysystem`** (in PIE, console with `` ` ``): an on-screen overlay of the viewed actor's attributes, owned tags, active GEs and granted abilities. `AbilitySystem.Debug.NextCategory` cycles the overlay pages. `AbilitySystem.Debug.SetCategory <name>` jumps to one.
- **Gameplay Debugger** (PIE, press `'` apostrophe): has an **Abilities** category (registered as `"Abilities"`) showing the selected actor's ASC state. Switch categories with the numpad.
- **Console commands** (registered by the plugin):
  - `AbilitySystem.Ability.ListGranted`, `.Grant <class>`, `.Activate <tag or class>`, `.Cancel`
  - `AbilitySystem.Effect.ListActive`, `.Apply <GE class>`, `.Remove`
  - `AbilitySystem.DebugAttribute <AttributeName>` (watch an attribute), `AbilitySystem.ClearDebugAttributes`
  - `AbilitySystem.DebugAbilityTags`, `AbilitySystem.DebugBlockedAbilityTags`
  - `AbilitySystem.DisplayGameplayCues 1` (draw cue events), `AbilitySystem.DisableGameplayCues 1`
- **Logging:** `log LogAbilitySystem Verbose` in the console (or via **Output Log → Settings**). Our own code will log tag changes in a project category (planned: `LogSG`) by binding `RegisterGameplayTagEvent` on the ASC.
- **Typical bugs and where to look:**
  - Ability won't activate → check `ActivationBlockedTags`, cost (can you pay?), and whether it was granted (`ListGranted`).
  - Attribute changes then snaps back → you modified the *current* value with a duration GE, or clamped in the wrong callback.
  - Nothing happens on a montage notify → the event tag sent doesn't exactly match the one `WaitGameplayEvent` waits for.
  - ASC calls crash or no-op → `InitAbilityActorInfo` was never called for that actor.
