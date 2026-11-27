#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SG/Combat/SGReactionHandler.h"
#include "SGReactionComponent.generated.h"


DECLARE_MULTICAST_DELEGATE_OneParam(FSGOnReactionNotice, const FSGReactionNotice&);
DECLARE_MULTICAST_DELEGATE_OneParam(FSGOnIncomingAttack, AActor* /*Attacker*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FSGOnWindowsChanged, bool /*bAnyOpen*/);

/**
 * The DEFENDER's side of reaction windows (M5). Lives on the hero (enemies don't react yet).
 *
 * The attacker's attack ability drives it, one incoming attack at a time:
 *   BeginIncomingAttack -> (OpenWindow ... CloseWindow) per hit -> EndIncomingAttack
 * and the player's reaction buttons call HandleReactionInput(Reaction.*) in between.
 *
 * It keeps the open windows, routes each input and each closing window to the handler of that window's
 * type (USGReactionHandler), and judges PERFECT DEFENSE at the end: every hit defended -> State.PerfectDefense
 * on the owner's ASC (the battle flow turns that into a doubled next turn) plus bonus Spirit.
 *
 * Why a component and not more battle-subsystem code: the windows belong to the unit being attacked,
 * and a component can be given to any unit (an enemy that parries later) with its own handlers and tuning.
 */
UCLASS(ClassGroup = "SG", meta = (BlueprintSpawnableComponent))
class TESTINGTBRPGDESIGNS_API USGReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USGReactionComponent();

	// ---- Driven by the attacker's attack ability ----
	void BeginIncomingAttack(AActor* Attacker);
	void OpenWindow(const FSGHitSpec& Hit, float Duration, AActor* Attacker);
	/** Closes the window and returns what happens to its hit. A hit with no open window lands as authored. */
	FSGHitOutcome CloseWindow(const FSGHitSpec& Hit);
	/** Judges Perfect Defense. Returns true if every hit of the attack was defended. */
	bool EndIncomingAttack();

	// ---- Player input ----
	/** A reaction button was pressed. Returns true if it answered an open window. */
	bool HandleReactionInput(const FGameplayTag& ReactionType);

	bool IsUnderAttack() const { return bUnderAttack; }
	bool HasOpenWindow() const { return OpenWindows.Num() > 0; }

	// ---- For handlers ----
	/** Adds Spirit to the owner through a GameplayEffect. Returns the amount actually gained (after the clamp). */
	float GrantSpirit(float Amount);
	void BroadcastNotice(const FSGReactionNotice& Notice) { OnReaction.Broadcast(Notice); }

	FSGOnReactionNotice OnReaction;
	FSGOnIncomingAttack OnIncomingAttackStarted;
	FSGOnIncomingAttack OnIncomingAttackEnded;
	FSGOnWindowsChanged OnWindowsChanged;

protected:
	// One handler per reaction type this unit can perform. A Parry handler is added by default.
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Reactions")
	TArray<TObjectPtr<USGReactionHandler>> Handlers;

	// Extra Spirit for defending every hit of an attack (on top of the per-parry gain).
	UPROPERTY(EditDefaultsOnly, Category = "Perfect Defense", meta = (ClampMin = "0"))
	float PerfectDefenseSpiritBonus = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Perfect Defense")
	FText PerfectDefenseLabel;

	UPROPERTY(EditDefaultsOnly, Category = "Perfect Defense")
	FLinearColor PerfectDefenseColor = FLinearColor(1.0f, 0.82f, 0.25f);

	// Feel when a hit gets through (every hit gets feedback, Bible "feel first").
	UPROPERTY(EditDefaultsOnly, Category = "Feel")
	FSGHitFeel UndefendedHitFeel;

private:
	USGReactionHandler* FindHandler(const FGameplayTag& ReactionType) const;
	FSGReactionWindow* FindWindow(const FGameplayTag& Type, int32 HitId);

	TArray<FSGReactionWindow> OpenWindows;
	TWeakObjectPtr<AActor> CurrentAttacker;
	bool bUnderAttack = false;
	int32 HitsResolved = 0;
	int32 HitsDefended = 0;
};
