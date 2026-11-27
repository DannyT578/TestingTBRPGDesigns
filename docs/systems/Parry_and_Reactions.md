# Parry and Reaction Windows

**Purpose:** E33-style defence on enemy turns. Every enemy hit carries a **reaction window** authored on its attack montage.
- Press **Parry** (F / gamepad RB) while the window is open and the hit is **negated**.
- Each parry fills the **Spirit** meter.
- Parry **every** hit of an attack and you earn a **Perfect Defense**: bonus Spirit, and the hero's **next turn has two actions**.
- On a parry the Rougarou steps between the hero and the attacker and takes the blow (placeholder animation).
- **Shots are projectiles** (owner request, 2026-11-27): the Siege's cannon and the Ranged minion's gun fire an orb. The **orb is the parry cue**: its window opens 0.3 s before it reaches the hero, and the hit lands when it arrives. A parried orb is batted back at the shooter and hits it for **60% of the damage it would have done to the hero** (owner request, 2026-11-27).

Built in M5 (2026-11-27).

## Where it lives

| Piece | Where | Role |
| --- | --- | --- |
| `USGReactionWindowNotifyState` | `SG/Combat/SGReactionWindowNotifyState.h` | **The window**, an AnimNotifyState on a montage: `ReactionType` (tag), `HitId`, `DamageScale`. Sends GameplayEvents on begin/end |
| `AM_SG_*_Combo`, `AM_SG_Ranged_Shot` | `/Game/_SG/Enemies/Montages/` | Enemy attacks: Paragon clips strung together, one window per hit |
| `USGEnemyDefinition.AttackMontage` | `DA_Enemy_*` | Which montage an enemy attacks with |
| `USGAttackAbility` (montage path) | `SG/Abilities/SGAttackAbility.cpp` | Plays the montage (`PlayMontageAndWait`), listens for window events (`WaitGameplayEvent`), applies each hit |
| `USGReactionComponent` | `SG/Combat/SGReactionComponent.h`, on `ASGHeroCharacter` | **The defender's side:** open windows, input routing, Perfect Defense, Spirit grants |
| `USGReactionHandler` / `USGParryHandler` | `SG/Combat/SGReactionHandler.h` | **One class per reaction type.** Parry: negate, +Spirit, hit feel, lockout on a mistimed press |
| `USGSpiritGainEffect` | `SG/Abilities/SGSpiritGainEffect.h` | Instant GameplayEffect: `Spirit += SetByCaller(Data.SpiritGain)` |
| `ASGPlayerController.ReactionInputs` | `BP_SGPlayerController` | Button → reaction tag (`IA_Parry` → `Reaction.Parry`) |
| `IA_Parry` + mappings F / Gamepad Right Shoulder | `/Game/_SG/Input/`, `IMC_SG_Battle` | The parry button |
| `ASGBeastActor::CoverBlock / EndCover` | `SG/Beasts/SGBeastActor.cpp` | The beast steps in front on a parry and walks home after the attack |
| `USGProjectileNotify` | `SG/Combat/SGProjectileNotify.h` | "SG Fire Projectile" notify: placed at the frame a shot leaves the gun. Speed, window length, hit id, damage share, muzzle bone |
| `ASGProjectile` / `BP_SGProjectile_Orb` | `SG/Combat/SGProjectile.h`, `/Game/_SG/Combat/Projectiles/` | The flying shot: opens its window `WindowSeconds` before arrival, reports arrival, then bursts or is deflected. Orb = Mixed Magic `NS_Dark_Solo_Projectile` / `NS_Dark_Solo_Impact` |
| `USGClipAnimInstance` montage slot | `SG/Animation/SGClipAnimInstance.cpp` | Lets montages (and their notifies) play on minions, which have no Anim Blueprint |
| `USGBuildCombatContentCommandlet` | `SG/Editor/` | Generated the first draft of the montages and `IA_Parry` (see "Rebuilding the montages") |

## How it connects

```mermaid
sequenceDiagram
    participant BS as USGBattleSubsystem
    participant AB as USGAttackAbility (enemy)
    participant M as Montage + window notifies
    participant RC as USGReactionComponent (hero)
    participant PH as USGParryHandler
    participant P as Player (Parry)
    BS->>AB: Event.Action.Attack (Target = hero)
    AB->>RC: BeginIncomingAttack
    AB->>M: PlayMontageAndWait + WaitGameplayEvent(Event.Reaction)
    M-->>AB: Event.Reaction.WindowOpen (OptionalObject = notify)
    AB->>RC: OpenWindow(type, hit id, damage scale)
    P->>BS: F / RB
    BS->>RC: HandleReactionInput(Reaction.Parry)
    RC->>PH: TryReact -> window marked reacted
    M-->>AB: Event.Reaction.WindowClose
    AB->>RC: CloseWindow
    RC->>PH: ResolveHit -> negated, +Spirit, hitstop, PARRY!
    RC-->>AB: outcome (negated: no damage)
    Note over AB: ...one open/close pair per hit...
    M-->>AB: montage completed
    AB->>RC: EndIncomingAttack -> all hits defended? State.PerfectDefense +bonus Spirit
    AB-->>BS: ability ended -> next turn
    Note over BS: hero's next turn: consume State.PerfectDefense -> one extra action
```

**Key rule: a hit lands when its window CLOSES.** The window is "the moment before the blow".
- Drag the **end** of a window on the timeline to move the impact.
- Drag its **start** to give more (or less) warning.

One notify holds both the hit and its parry timing, so they can't drift apart.

**Shots:** a fire-projectile notify sends `Event.Attack.FireProjectile`. The attack ability spawns the orb at the muzzle bone and flies it at the target. The **orb** calls `OpenWindow` when it is `WindowSeconds` from the target, and the ability resolves the hit (`CloseWindow` → damage or deflect) when it arrives. The ability ends only after the montage has finished **and** every orb is gone, so a late shot still belongs to its attack.
- **A parried orb flies back to the shooter** (1.5× speed) and bursts on it.
- The reflected amount is computed **when parried**: `(shooter Attack − hero Defense × DefenseWeight) × DamageScale × ReflectedShotDamage`, rounded, minimum 1. The orb applies it as `Data.FlatDamage` on `USGDamageEffect`, which skips the formula. This way the minion's own Defense doesn't shrink it, and it really is "60% of what it would have done".
- The battle message reads "Siege Minion's shot is sent back - Siege Minion takes N". A reflected shot can finish the shooter off. A farther target means a later window, because the window follows the orb, not the animation.

**Why events and not direct calls:** the notify only knows "my mesh's owner". It sends a GameplayEvent to that actor's ASC, and the attack ability, which knows the target, listens for it. This keeps the notify usable on any montage, battle or not. In the montage editor preview there is no ASC, so it does nothing.

## Rules in detail
- **One press answers one window,** the earliest unanswered one. Overlapping windows (fast combos) need one press each.
- **Mistimed press** (no window open): Parry is ignored for `MissLockoutSeconds` (0.35 s), with a grey "Too early" pop-up. Mashing therefore loses. Presses during the hero's own turn are ignored and never cause a lockout.
- **Damage:** each hit deals `attack damage × DamageScale` (per window). Each hit rolls its own crit.
- **Perfect Defense:**
  - Requires every resolved hit of the attack to be defended by a handler with `bCountsForPerfectDefense`.
  - Sets the loose tag `State.PerfectDefense`. At the start of the hero's next turn the battle flow removes it and grants **1 extra action**: after the first action, the hero's turn comes straight back.
  - The turn bar shows `[ Hero x2 ]`.
  - It doesn't stack and doesn't carry into the next battle; a retry clears it.
- **Spirit:** +10 per parry, +20 for a Perfect Defense, clamped to MaxSpirit (100) by the AttributeSet.
- **Feel:**
  - Parry: hitstop 0.07 s + 1.2° shake on the hero and attacker.
  - Hit taken: 0.04 s + 0.8°.
  - Both play at the window's close (the contact).

## Tuning

| Where | Value | Default |
| --- | --- | --- |
| Montage timeline | window position / length per hit | first draft: 0.30 s ending at the estimated impact |
| Window / shot notify details | `DamageScale` | Siege 0.5/0.5/0.7 (three shots), Melee 0.6/0.6, Ranged 1.0 (one shot), Super 0.5/0.5/0.7 |
| Shot notify details | `Speed`, `WindowSeconds`, `MuzzleSocket` | 1100 cm/s, 0.30 s, `gun_slide` |
| `BP_SGHero` → Reactions → Parry | `ReflectedShotDamage` | 0.6 (share of the shot's would-be damage dealt back to its shooter; 0 = harmless deflect) |
| `BP_SGProjectile_Orb` | `TrailSystem`, `ImpactSystem`, `DeflectSystem`, `AimHeight`, `DeflectSeconds` | Dark Solo orb / impact, 30 cm, 0.35 s |
| `BP_SGHero` → Reactions → Handlers → Parry | `SpiritPerParry`, `MissLockoutSeconds`, `ParryFeel`, labels/colour | 10, 0.35 s, (0.07 s, 1.2°, 0.18 s) |
| `BP_SGHero` → Reactions | `PerfectDefenseSpiritBonus`, `UndefendedHitFeel` | 20, (0.04 s, 0.8°) |
| `BP_SGBeast_Rougarou` | `CoverAnimation`, `CoverDistance`, `CoverStepSeconds`, `CoverReturnSeconds` | KnockBack, 140 cm, 0.12 s, 0.35 s |
| Project Settings → SG Battle Settings | `bShowReactionWindows` | on: a white diamond over the hero while a window is open |
| | `DebugAutoReactChance` | 0.75: auto battle presses Parry as each window opens |

**To feel the difference** (the M5 "done when"):
1. Open `AM_SG_Siege_Combo`.
2. On the **Reactions** track, drag the edges of `Parry window #2` (shorter = harder), and save.
3. Play room 03.
4. With `bShowReactionWindows` on, the diamond shows exactly what you changed. Turn it off to judge by the animation alone.

## Extending it: a new reaction type (e.g. Dodge)
1. Add a tag `Reaction.Dodge` (in `SGGameplayTags` or the editor's tag list).
2. Write `USGDodgeHandler : USGReactionHandler`. Set `ReactionType = Reaction.Dodge` and override `ResolveHit`, e.g. negate and move the hero.
3. Add it to `BP_SGHero` → Reactions → Handlers.
4. Make `IA_Dodge`, map a key in `IMC_SG_Battle`, and add `{IA_Dodge, Reaction.Dodge}` to `BP_SGPlayerController.ReactionInputs`.
5. On a montage, add an SG Reaction Window with `ReactionType = Reaction.Dodge`.

No existing class changes. A dodge window can't be parried, and the reverse is true too, because each handler only sees its own tag.

## Rebuilding the montages
The montages were generated once by a commandlet. Run it with the **editor closed**:
```
UnrealEditor-Cmd.exe TestingTBRPGDesigns.uproject -run=SGBuildCombatContent            (creates what's missing)
UnrealEditor-Cmd.exe TestingTBRPGDesigns.uproject -run=SGBuildCombatContent -report    (clip lengths + impact estimates)
UnrealEditor-Cmd.exe TestingTBRPGDesigns.uproject -run=SGBuildCombatContent -force     (REBUILDS: loses hand-tuned windows)
UnrealEditor-Cmd.exe TestingTBRPGDesigns.uproject -run=SGBuildCombatContent -force -only=AM_SG_Siege_Combo   (rebuild just these, comma-separated)
```
How it builds them:
- **Impact estimate:** the frame where the fastest major bone (weapons, hands, arms; no fingers or debris) peaks in speed, in the middle 70% of the clip.
- Every clip of a combo except the last is **cut 0.3 s after its impact**, so the next blow follows quickly.
- After the first build these are ordinary assets: tune them by hand, and don't run `-force` unless you want to start over.

## Gotchas
- **Never mix additive and full-body clips in one montage.** Paragon's Siege `Fire_*` clips are *additive* (offsets from `Idle`), and its `MeleeAttack_A` is full-body. The engine decides whether a montage track is additive from its **first** clip only. The first Siege combo (Fire_A, Fire_B, MeleeAttack_A) therefore added the full-body melee pose on top of the idle: every bone offset doubled and the minion turned into a distorted giant (owner bug report, 2026-11-27). The Siege combo is now three shots (Fire_A/B/C, all additive), and the commandlet refuses to build a mixed combo. Check a clip's **Additive Anim Type** in its asset details before adding it.
- **Montages on minions need the clip player's slot.** `USGClipAnimInstance` evaluates the `DefaultSlot` montage slot like an Anim Blueprint's Slot node. It must also *report the slot's weight every update*: the engine only fires a montage's notifies when its slot is relevant (`FAnimInstanceProxy::IsSlotNodeRelevantForNotifies`). A montage on another slot name would play silently, with no pose and no windows.
- **Segment joins pop.** Montage segments don't blend into each other, so a combo of separate Paragon clips snaps between them. Real combo animations (animation side track) fix this.
- **Low frame rate:** at the background editor's ~8 FPS, a window shorter than a frame opens and closes in the same tick. Auto battle reacts inside `OpenWindow`, so tests still pass, but a human can't hit it. Judge feel at real frame rates.
- **Hitstop slows the montage too** (per-actor time dilation on the attacker), so the windows after a parry shift by the hitstop length. That's intended: the rhythm stays in sync with what you see.
- Debug: the `LogSG` lines `Reaction window OPEN/CLOSE`, `Reaction Reaction.Parry on hit #n, 0.123s into a 0.30s window` and `Incoming attack over: x/y hits defended` show exactly how early a press was.
