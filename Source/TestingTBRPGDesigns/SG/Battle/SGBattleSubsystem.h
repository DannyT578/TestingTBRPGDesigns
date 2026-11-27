#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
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
class USGBattleHUD;
class USGBattleTransition;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSGBattleEvent, ASGEncounter*, Encounter);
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
	SelectingTarget,  // hero picked Attack: choosing an enemy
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
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGBattleSubsystem : public UWorldSubsystem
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
	void HandleCancel();
	void HandleNavigate(const FVector2D& Direction);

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
	void ExecuteAttack(ASGCombatUnit* Attacker, ASGCombatUnit* Target);
	void EndTurn();
	bool CheckBattleOver();
	void HandleAbilityEnded(UGameplayAbility* Ability);
	void HandleHealthChanged(const FOnAttributeChangeData& Change);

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
	int32 MenuIndex = 0;
	int32 TargetIndex = 0;
	FText LastMessage;

	// Strong (UPROPERTY): the subsystem OWNS these for the battle's duration.
	UPROPERTY() TObjectPtr<ULevelStreamingDynamic> StageStreaming;
	UPROPERTY() TObjectPtr<USGBattleTransition> Transition;
	UPROPERTY() TArray<TObjectPtr<ASGEnemyUnit>> SpawnedEnemies;
	UPROPERTY() TObjectPtr<USGBattleHUD> HUD;

	FTimerHandle FlowTimer;
	FTimerHandle TurnTimer;
};
