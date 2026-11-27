# 2026-11-27 · 17 · M5 follow-up: giant-minion fix, projectile orbs

## Task
Owner playtest of worklog 16:
- **Parry "works perfect".**
- **Bug:** during enemy attacks the minion became **huge** and distorted, so the attack and the cue couldn't be seen (screenshot: first fight, Siege).
- **Request:** ranged attacks should fire **projectiles**, and the projectile should start the parry window. Set up an orb shot at the player.
- Questions:
  - "Room 03 / 05": these are the level's rooms 01 start, 02 hall, **03 first fight**, 04 hall, **05 second fight**.
  - The parry key is **F / RB**.

## Result (builder-verified in PIE, with auto battle on)
- **Giant minion: cause found and fixed.**
  - Temporary logging in the clip player showed the montage and the idle **both at full weight** (slot 1.00, source 1.00), with bone offsets doubled.
  - The cause: Siege `Fire_A/B` are **additive** clips, and `MeleeAttack_A` is full-body. The engine decides additive-ness from a track's first clip, so the melee pose was *added* onto the idle.
  - Fix: the Siege combo is now `Fire_A → Fire_B → Fire_C`, all additive and all orb shots. The commandlet refuses mixed combos. The logging is removed.
  - Captures in PIE: the Siege is normal size **mid-combo**.
- **Orbs:**
  - First fight: three orbs per Siege attack.
  - Second fight: one per Ranged attack.
  - Each logs `Projectile … fired`, then the window opens as the orb nears and closes on arrival. Parried orbs are negated; unparried ones hit (8 dmg Ranged, 4 Siege).
  - A capture shows the purple orb being batted back toward the Siege, the PARRY! pop-up and the Rougarou covering the hero.
  - The enemy turn waits for orbs in flight; Perfect Defense works with orbs too.
  - Won the first fight in round 3 and the second in round 8. No LogSG warnings or errors. C++ built with no warnings.
- **Not verified by the builder:** pressing F/RB by hand against an orb, and how the orb speed (1100 cm/s) and window (0.3 s) feel.

## Changed
- **New C++:**
  - `SG/Combat/SGProjectile` (`ASGProjectile`: flies at the target, opens the window `WindowSeconds` before arrival, deflects or bursts).
  - `SG/Combat/SGProjectileNotify` ("SG Fire Projectile").
  - `FSGHitSpec` (reaction type, hit id, damage share), shared by window notifies and shots.
- **`USGReactionComponent::OpenWindow/CloseWindow`** take an `FSGHitSpec`.
- **`USGAttackAbility`:** `WaitGameplayEvent(Event.Attack.FireProjectile)` spawns shots; `ResolveHit()` is shared; `FinishMontageAttack()` waits for shots in flight; leftover shots are destroyed if the ability is cut short.
- **New tag:** `Event.Attack.FireProjectile`.
- **Commandlet:**
  - Projectile hits.
  - Creates `BP_SGProjectile_Orb`.
  - Muzzle bone fallback (`gun_slide`, `weapon_gun_r`).
  - `-only=A,B` filter.
  - Additive/full-body mix check.
- **Content:**
  - New `/Game/_SG/Combat/Projectiles/BP_SGProjectile_Orb`.
  - `AM_SG_Siege_Combo` and `AM_SG_Ranged_Shot` rebuilt (both untouched by hand since generation). Melee and Super were not touched.
- **Docs:** Parry_and_Reactions (projectiles, additive gotcha, tuning) and ASSET_INVENTORY.

## Design decisions
- **The projectile, not the animation, times the parry for shots.** The window follows the orb, so what you watch is what you react to, and distance changes the timing naturally.
- **The ability spawns the shot** (the notify only signals), because only the ability knows the target. This is the same pattern as the window notify.
- **A parried orb flies back at the shooter** and bursts there: clear feedback that the parry "sent it back". There's no damage to the shooter (no counter, owner answer A5).
- **A shot can't fail to give a window:** if it would arrive within one frame, the window opens and closes in that frame, like a too-short montage window.

## UE concepts used
- Additive animations (`AAT_LocalSpaceBase`, reference pose) and how a montage track inherits additive-ness from its first segment
- `FAnimInstanceProxy::GetSlotWeight` (source weight = 1 − non-additive weight)
- Spawning actors from an ability, native delegates (`DECLARE_DELEGATE_OneParam`)
- `UNiagaraComponent::SetAsset`, `UNiagaraFunctionLibrary::SpawnSystemAtLocation`
- `FKismetEditorUtilities::CreateBlueprint` / `CompileBlueprint` in a commandlet

## Mistakes fixed
- **Mixing additive and full-body clips in one montage** (the giant). It wasn't caught in worklog 16 because the PIE captures couldn't see the stage and auto battle only reads logs. Lesson: check *Additive Anim Type* before combining clips, and look at the battle when the editor is in front.
- **`FParse::Value` stops at commas by default,** so `-only=A,B` only built A. Fixed with `bShouldStopOnSeparator = false`.
- **A `friend` declaration** can't grant access to a free function in an anonymous namespace. Replaced with an editor-only `SetVisuals()`.
- **Shadowed variable** `Bone` (C4456 is an error in this module).

## Placeholders
- The orb is the Mixed Magic "Dark Solo" orb (purple); Mesoamerican glyph shots come with M7 reskins.
- The Siege has lost its melee swing (all shots now). A melee hit would need a full-body clip in its own montage, or a second montage.

## Known issues / next steps
- **Owner playtest:** parry orbs by hand, and the giant is gone.
- Orb **speed and window** live on each shot notify (`AM_SG_Siege_Combo` / `AM_SG_Ranged_Shot` → "Fire projectile #n").
- Shot 2 and 3 of the Siege can be in flight together: one press answers one orb (earliest first).
- Commit after the playtest, with worklog 16: `M5: parry reaction windows, projectile orbs, Perfect Defense, Spirit gain, beast cover`.

## Addendum: reflected shot damage (owner request, same day)
Owner: "I do like the reflection, but let's have the enemy take very small amounts of damage from it, like 60% of the damage it would've done."
- The Parry handler has a new `ReflectedShotDamage` (0.6), carried to the attack ability on `FSGHitOutcome.ReflectDamageFraction`.
- When an orb is parried, the ability computes the shot's would-be damage against the hero (no variance or crit) × 0.6, rounded, minimum 1, and hands it to the orb.
- The orb flies all the way back and applies it to the shooter as `Data.FlatDamage`. `USGDamageExecution` uses a flat amount as-is.
- The attack (and so the turn) now waits until deflected orbs have landed on their shooter (`OnFinished`), so the damage and any death happen inside the enemy's own turn.
- Message: "X's shot is sent back - X takes N".
- **Verified in PIE (first fight, auto battle):** parried Siege shots reflected for 2, 2 and 3 (shot would-be damage 4, 4 and 5.6, times 0.6). The last reflection landed before "Incoming attack over", so the turn waited. Won in round 3, no warnings. Build clean.
