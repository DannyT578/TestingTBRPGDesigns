#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "ActiveGameplayEffectHandle.h"
#include "SGBattleSubsystem.generated.h"

class APlayerController;
class ASGBattleArena;
class ASGCombatUnit;
class ASGEncounter;
class ASGEnemyUnit;
class ASGHeroCharacter;
class ASGPlayerController;
class UCameraModifier;
class UGameplayAbility;
class ULevelStreamingDynamic;
class USGAimRing;
class USGBattleHUD;
class USGBattleTransition;
class USGSkillDefinition;
class USGAccessoryDefinition;
class UNiagaraSystem;
class UNiagaraComponent;
class USceneComponent;
struct FOnAttributeChangeData;
struct FSGReactionNotice;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSGBattleEvent, ASGEncounter*, Encounter);

/** A buff that lasts a number of its owner's turns (GE durations are in seconds, so the battle counts). */
struct FSGTimedBuff
{
	TWeakObjectPtr<ASGCombatUnit> Owner;
	FActiveGameplayEffectHandle Effect;
	int32 TurnsLeft = 0;
	FText Label;
	// The buff's look on its owner: it lasts exactly as long as the buff.
	TWeakObjectPtr<UNiagaraComponent> Aura;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSGTurnEvent, ASGCombatUnit*, Unit);

/** Where the battle flow is, from the world's point of view. */
UENUM(BlueprintType)
enum class ESGBattlePhase : uint8
{
	Idle,          // exploring
	CoveringIn,    // transition hiding the exploration view
	LoadingStage,  // stage level streaming in behind the cover
	Fighting,      // on the stage, turns running
	CoveringOut,   // transition hiding the stage before returning (or before a retry)
};

/** Where the fight is, from the turn system's point of view. */
UENUM(BlueprintType)
enum class ESGTurnState : uint8
{
	None,             // between turns / not fighting
	AwaitingCommand,  // hero's turn: action menu open
	SelectingSkill,   // hero picked Beast Skill / Spirit Special: choosing which (M6)
	SelectingGear,    // hero picked Gear: choosing an accessory to change into (costs turns)
	SelectingTarget,  // hero picked Attack (or a single-target skill): choosing an enemy
	Aiming,           // hero picked a target: the aim ring is up (M4)
	EnemyThinking,    // short pause before an enemy acts
	Acting,           // an ability is playing out
	Victory,          // all enemies down
	GameOver,         // hero down: Retry / Quit menu
};

/**
 * The single entry point for battles in a world, and the battle's rules (decision 0004).
 *
 * Stages (decision 0005): the fight happens on a stage level streamed in behind a transition while
 * the exploration level stays loaded.
 *
 * Turns: every round, living units are ordered by Speed (ties: hero first, then formation order).
 * On the hero's turn the action menu opens; enemies attack the hero after a short pause. Actions are
 * GameplayAbilities triggered by gameplay events; damage is a GameplayEffect; the subsystem only
 * listens (Health changes, ability ended) and decides what happens next.
 *
 * Aim ring (M4): between the hero's target confirm and the Attack ability, the subsystem runs a
 * USGAimRing (input in, HUD out) and sends its result with the attack event. It is a TICKABLE world
 * subsystem only for that: the ring needs per-frame time, everything else runs on timers.
 *
 * Parry (M5): during an enemy's attack the player's reaction buttons go to the hero's USGReactionComponent
 * (the attack ability and the montage's windows do the rest). The subsystem only shows the results and
 * turns State.PerfectDefense into a doubled turn: the hero's next turn comes back once after it ends.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGBattleSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Starts a battle against Encounter's formation. Returns false if one is already running or the encounter isn't usable. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool StartBattle(ASGEncounter* Encounter, APlayerController* Player);

	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsInBattle() const { return Phase != ESGBattlePhase::Idle; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	ESGBattlePhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	ESGTurnState GetTurnState() const { return TurnState; }

	/** Enemy units spawned for the current battle (empty outside battle). */
	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ASGEnemyUnit*> GetEnemyUnits() const;

	// ---- Player input (forwarded by ASGPlayerController while battle contexts are active) ----
	void HandleConfirm();
	void HandleConfirmReleased();
	void HandleCancel();
	void HandleNavigate(const FVector2D& Direction);
	/** A reaction button (Parry) was pressed. Only counts while an enemy is acting. */
	void HandleReaction(const FGameplayTag& ReactionType);

	/**
	 * A skill applied a buff to Owner that lasts Turns of Owner's turns (removed by the battle, M6).
	 * Turns is capped at SGBattleSettings.MaxBuffTurns. Aura (optional) is stopped when the buff ends.
	 */
	void RegisterTimedBuff(ASGCombatUnit* Owner, FActiveGameplayEffectHandle Effect, int32 Turns, const FText& Label,
		UNiagaraComponent* Aura = nullptr);

	/**
	 * Spawns a battle VFX that is guaranteed to end: after MaxSeconds (< 0 = SGBattleSettings.MaxEffectSeconds,
	 * 0 = only when its owner stops it), and in any case when the battle ends. Pack systems that loop forever
	 * would otherwise stay in the world after the fight. AttachTo: follow a component (Location is world space).
	 */
	static UNiagaraComponent* SpawnEffect(const UObject* WorldContext, UNiagaraSystem* System, const FVector& Location,
		const FRotator& Rotation = FRotator::ZeroRotator, USceneComponent* AttachTo = nullptr, float MaxSeconds = -1.0f);

	/** Fades an effect out (it stops spawning, then is destroyed). */
	void StopEffect(UNiagaraComponent* Effect);

	// Fires when the battle is visible and ready (after the reveal), not when it is requested.
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FSGBattleEvent OnBattleStarted;

	// Fires when the player is back in exploration.
	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FSGBattleEvent OnBattleEnded;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FSGTurnEvent OnTurnStarted;

protected:
	// Battles only exist in game worlds (PIE and packaged), never in the editor's own world.
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	// ---- World flow ----
	void BeginStageLoad();
	UFUNCTION() void HandleStageShown();
	void BeginFight();
	void SummonBeast();
	void HideBeast();
	void FinishBattle();
	void ReturnToExploration();
	void RetryBattle();
	void RestageForRetry();
	void Abort(const TCHAR* Reason);

	// ---- Turn flow ----
	void StartRound();
	void NextTurn();
	void EnemyAct();
	void ExecuteAttack(ASGCombatUnit* Attacker, ASGCombatUnit* Target, float AimMultiplier = 1.0f, FGameplayTag AimGrade = FGameplayTag());

	// ---- Skills (M6) ----
	bool IsActionAvailable(int32 Index) const;
	void OpenSkillMenu(bool bSpiritSpecials);
	void ConfirmSkill();
	/** Runs PendingSkill's granted ability on Targets with the aim result. */
	void ExecuteSkill(const TArray<ASGCombatUnit*>& Targets, float AimMultiplier = 1.0f, FGameplayTag AimGrade = FGameplayTag());
	TArray<ASGCombatUnit*> GetSkillTargets(ASGCombatUnit* Picked) const;
	void TickTimedBuffs(ASGCombatUnit* TurnOwner);
	void ClearTimedBuffs();
	/** Removes every battle VFX still alive (battle end, retry, abort). */
	void ClearBattleEffects();

	// ---- Gear (post-slice): change an accessory mid-battle, at the cost of turns ----
	void OpenGearMenu();
	void ConfirmGear();
	/** One hero turn spent changing; the accessory goes on when the last one is spent. */
	void ProgressGearSwap();
	FText DescribeGear(const USGAccessoryDefinition* Accessory) const;

	// Pauses between turns, scaled by the player's Battle speed setting.
	float ThinkSeconds() const;
	float GapSeconds() const;
	/** Debug auto battle: picks Attack or a skill like a simple player would. */
	void PlayAutoTurn();
	/** Victory: XP for the defeated formation; returns extra seconds to hold the screen for a level-up. */
	float AwardVictoryXP();

	// ---- Aim ring (M4) ----
	/** Hero attacks Target: through the aim ring if the hero has one, otherwise straight away. */
	void BeginHeroAttack(ASGCombatUnit* Target, bool bAutoAim);
	void TickAim(float DeltaTime);
	void PushAimView(bool bNewGrade);
	void ResolveAim();
	void EndTurn();
	bool CheckBattleOver();
	void HandleAbilityEnded(UGameplayAbility* Ability);
	void HandleHealthChanged(const FOnAttributeChangeData& Change);
	void HandleSpiritChanged(const FOnAttributeChangeData& Change);

	// ---- Reactions (M5) ----
	void HandleReactionNotice(const FSGReactionNotice& Notice);
	void HandleReactionWindowsChanged(bool bAnyOpen);

	// ---- Staging helpers ----
	void StageUnits(ASGBattleArena* Arena);
	void SpawnEnemy(const struct FSGFormationSlot& Slot, const FTransform& Spot);
	void DestroyEnemies();
	void BindCombatants();
	void UnbindCombatants();
	ASGBattleArena* FindArenaInStage() const;
	TSoftObjectPtr<UWorld> ResolveStage() const;
	ASGHeroCharacter* GetHero() const;
	TArray<ASGEnemyUnit*> GetLivingEnemies() const;

	// ---- UI ----
	void CreateHUD();
	void DestroyHUD();
	void RefreshHUD();
	void ShowMessage(const FText& Message);

	/** Moves a unit so its capsule bottom rests on a floor-level spot. */
	static void PlaceUnitOnSpot(ASGCombatUnit* Unit, const FTransform& Spot);

	ESGBattlePhase Phase = ESGBattlePhase::Idle;
	ESGTurnState TurnState = ESGTurnState::None;

	// Weak: the subsystem must not keep a destroyed actor alive (e.g. level unloaded mid-battle).
	TWeakObjectPtr<ASGEncounter> ActiveEncounter;
	TWeakObjectPtr<ASGPlayerController> ActivePlayer;
	TWeakObjectPtr<ASGBattleArena> ActiveArena;
	TWeakObjectPtr<UCameraModifier> ActiveCameraModifier;
	TWeakObjectPtr<ASGCombatUnit> CurrentActor;

	// Where the hero stood (and looked) when the battle started: restored on return.
	FTransform ReturnTransform;
	FRotator ReturnControlRotation;

	// Everyone in this battle (hero first, then enemies in formation order) and who is left to act this round.
	UPROPERTY() TArray<TObjectPtr<ASGCombatUnit>> Combatants;
	TArray<TWeakObjectPtr<ASGCombatUnit>> TurnQueue;
	int32 Round = 0;
	// Extra hero actions still owed this turn (Perfect Defense = 1). Each is a fresh hero turn right after.
	int32 HeroBonusActions = 0;
	bool bInBonusAction = false;
	int32 MenuIndex = 0;
	int32 TargetIndex = 0;

	// Skill choice (M6): the open list, the highlighted entry, and the skill chosen for this turn.
	TArray<const USGSkillDefinition*> SkillMenu;
	bool bSkillMenuIsSpecials = false;
	int32 SkillMenuIndex = 0;
	UPROPERTY() TObjectPtr<const USGSkillDefinition> PendingSkill;
	TArray<FSGTimedBuff> TimedBuffs;
	FText LastMessage;

	// Gear: the open list, and a change in progress (it carries over the hero's next turns).
	TArray<const USGAccessoryDefinition*> GearMenu;
	int32 GearMenuIndex = 0;
	UPROPERTY() TObjectPtr<const USGAccessoryDefinition> SwapAccessory;
	int32 SwapTurnsLeft = 0;

	// Every VFX spawned through SpawnEffect, so the battle can remove them all when it ends.
	UPROPERTY() TArray<TObjectPtr<UNiagaraComponent>> BattleEffects;

	// Aim ring state for the current hero attack.
	UPROPERTY() TObjectPtr<USGAimRing> AimRing;
	TWeakObjectPtr<ASGCombatUnit> AimTarget;
	bool bAutoAim = false;          // debug auto battle plays the ring itself
	float AutoAimHeld = 0.0f;       // seconds the "virtual button" has been held
	float AutoAimReleaseAt = 0.0f;  // when it lets go
	int32 AimGradesShown = 0;       // grades already popped up on the HUD
	bool bAimResolved = false;
	FText PendingGradeLabel;        // prefixed to the next hit message ("PERFECT!  Hero hits...")

	// Strong (UPROPERTY): the subsystem OWNS these for the battle's duration.
	UPROPERTY() TObjectPtr<ULevelStreamingDynamic> StageStreaming;
	UPROPERTY() TObjectPtr<USGBattleTransition> Transition;
	UPROPERTY() TArray<TObjectPtr<ASGEnemyUnit>> SpawnedEnemies;
	UPROPERTY() TObjectPtr<USGBattleHUD> HUD;

	FTimerHandle FlowTimer;
	FTimerHandle TurnTimer;
};
