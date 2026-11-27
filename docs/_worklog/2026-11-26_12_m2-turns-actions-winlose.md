# 2026-11-26 · 12 · Turn queue, GAS attacks, damage, HUD, win/lose (M2 tasks 3–5)

## Task
- **M2.3:** Speed-based turn queue and round flow.
- **M2.4:** actions as GameplayAbilities, damage as a GameplayEffect with an execution, crits from Luck, enemy attacks with animations, an action menu with battle input.
- **M2.5:** win/lose (owner choice A9: a game-over screen with Retry battle / Quit), greybox UI.

Done as one build cycle, since all three share the battle subsystem.

## Result (builder-verified in PIE)
- **Room 05 ambush, run with the new Auto Battle debug setting:**
  - **Lost** with the original hero stats (120 HP): the Melee minion died in round 3 and was removed from the queue, then the hero went down in round 5. "DEFEATED" plus the **Game Over menu (Retry battle / Quit)** showed on screen (screenshot).
  - **Won** after rebalancing the hero (HP 200, ATK 30, DEF 12): 10 rounds, 2 crits, hero at 17 HP, "Battle WON", then the transition back to exploration.
- **Turn order:** Speed-sorted every round. The level 2 Ranged minion (SPD 12.1) acts before the hero (12); the Siege minion (6) acts after.
- **Damage matches the formula:** Ranged → Hero 10 (14.3 − 10 × 0.5 = 9.3), Hero → Melee 18 (20 − 5.5 × 0.5 = 17.25), and crits ×1.5 (e.g. 25 vs 17).
- **HUD shown live:** turn order, "Your turn", damage messages, enemy HP list ("down" when dead), the hero's HP/SR bars, and the action menu (Attack + 3 locked entries). Minion attack, hit and death clips play; dead minions keep their death pose.
- No LogSG, GAS or Blueprint warnings or errors.
- **Not verified by the builder:**
  - **Menu input** (choosing Attack, cycling targets, Retry/Quit). Simulated key presses (`SlateInspector.PressKey`, with and without clicking the viewport) never reached the PIE game's Enhanced Input. Two attempts, then I stopped and built Auto Battle instead.
  - **Retry battle** and **Quit** paths (they need menu input).
  - Room 03 single-Siege fight with the new stats (same code path as room 05).

  **Owner playtest:** see "How to play" in the milestone report.

## Changed
- **New C++:**
  - `SG/Core/SGGameplayTags.h/.cpp`
  - `SG/Abilities/SGAttackAbility.h/.cpp`, `SGDamageEffect.h/.cpp`, `SGDamageExecution.h/.cpp`
  - `SG/UI/SGBattleHUD.h/.cpp`
- **Rewritten:** `SG/Battle/SGBattleSubsystem.h/.cpp` (turn states, rounds, menu/target/game-over input, health and ability-ended listeners, victory/defeat, retry).
- **Modified:**
  - `SGCombatUnit`: `DefaultAbilities` (granted at BeginPlay), `IsDead` / `MarkDead` / `ClearDead`, presentation hooks, lunge.
  - `SGEnemyUnit`: battle clips, return to idle.
  - `SGHeroCharacter`: `DisplayName`, `ResetToStartingStats`, lunge defaults.
  - `SGEnemyDefinition`: Attack/HitReact/Death animations, `AttackImpactSeconds`.
  - `SGPlayerController`: Confirm/Cancel/Navigate actions bound in `SetupInputComponent`, forwarded to the subsystem.
  - `SGBattleSettings`: Combat, Turns, Debug, UI sections. The stub duration was removed.
- **Content:**
  - `IA_Confirm`, `IA_Cancel`, `IA_Navigate`, `IMC_SG_Battle` (exploration keys re-pointed; Enter, Esc, Backspace and gamepad B added).
  - `BP_SGPlayerController` battle contexts and actions.
  - Enemy definitions' battle clips.
  - `BP_SGHero` stats 200/30/12/12/5/100.

## Design decisions
- **Attack = GameplayAbility triggered by a gameplay event** carrying the target. The battle flow says "attack THIS"; hero and enemies use the same ability. Rejected: calling damage code directly from the subsystem (bypasses GAS: no tags, costs or cues later).
- **Damage = instant GE + Execution Calculation.** The formula reads the attacker's Attack and the defender's Defense at hit time. The crit is rolled in the ability and travels on the spec (SetByCaller `Data.Critical`), so the UI can show it.
- **The subsystem only listens:** Health-changed delegates (messages, death) and `AbilityEndedCallbacks` (next turn). The ability doesn't know about the battle flow.
- **Death = loose tag `State.Dead`,** which also blocks the attack ability via `ActivationBlockedTags`.
- **Native gameplay tags** (`UE_DEFINE_GAMEPLAY_TAG`): compile-checked, no ini editing.
- **HUD built in C++** (`RebuildWidget` constructs a `WidgetTree`), so it works with zero assets. Display-only; a WBP subclass can restyle it later via `BattleHUDClass`.
- **Menu input on the controller,** forwarded to the subsystem (menus belong to the player, not the body). Bound on Started, so one step per press.
- **Battle input context reuses the exploration keys** (duplicated IMC, actions re-pointed), so movement keys and the stick navigate menus with the same modifiers.
- **Hero restored after victory** (`bRestoreHeroAfterVictory`): there are no items yet, so attrition would make the second fight unwinnable.
- **Balance:** with only Attack available, 120 HP couldn't beat the ambush. Rebalanced to make it winnable but tight. Parry (M5) and the aim ring (M4) will be the real defensive and offensive levers; revisit numbers then.

## UE / GAS concepts used
`UGameplayAbility` (InstancedPerActor, AbilityTriggers, ActivationBlockedTags, CommitAbility, EndAbility), `UAbilityTask_WaitDelay`, `MakeOutgoingGameplayEffectSpec` + SetByCaller, `UGameplayEffectExecutionCalculation` + attribute capture definitions, `HandleGameplayEvent`, `GetGameplayAttributeValueChangeDelegate`, `AbilityEndedCallbacks`, loose gameplay tags, native gameplay tags, `UUserWidget` built in C++ (`WidgetTree`, `UCanvasPanelSlot`), single-node animation playback.

## Mistakes fixed
- `Slot` local variable shadowed `UWidget::Slot` (C4458 build error), renamed to `CanvasSlot`.
- Brace-initialising a `USTRUCT` with `GENERATED_BODY` isn't reliable, so I used a `MakeEntry` helper instead.

## Placeholders
- Hero attack = lunge (no animation). Beast Skill / Spirit Special / Item are locked. Enemy AI always attacks the hero.
- HUD is greybox text and bars.
- Hero stats are tuned for "only Attack exists".

## Known issues / next steps
- Owner playtest of menu input, Retry and Quit.
- In the editor, Esc is PIE's stop key, so use Backspace or B to cancel there.
- `DA_Formation_BossTest` is a placeholder (Q2).
- M2 is complete. Next is M3 (beast eruption), waiting for the owner's OK.
