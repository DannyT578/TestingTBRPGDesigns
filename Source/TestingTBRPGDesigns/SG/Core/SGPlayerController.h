#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "SGPlayerController.generated.h"

class UInputMappingContext;

/** A reaction button (M5): pressing Action answers reaction windows of ReactionType (e.g. IA_Parry -> Reaction.Parry). */
USTRUCT(BlueprintType)
struct FSGReactionInput
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> Action = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input", meta = (Categories = "Reaction"))
	FGameplayTag ReactionType;
};

/** One Enhanced Input mapping context and the priority it is added with. */
USTRUCT(BlueprintType)
struct FSGInputContextEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> Context = nullptr;

	// Higher priority wins when two contexts map the same key to different actions.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	int32 Priority = 0;
};

/** What the player is currently doing; each mode has its own set of input contexts. */
UENUM(BlueprintType)
enum class ESGPlayMode : uint8
{
	Exploration,
	Battle,
	Menu // title / end screen (M8): menu input only, the world paused behind a veil
};

/**
 * The player's "brain". Owns WHICH input mapping contexts are active.
 *
 * Why the controller and not the character: the character only knows how to react to actions
 * (move, look, jump). Deciding which set of actions exists right now (exploration vs. battle)
 * is a mode of the player, not of a body, and the controller survives pawn changes. Switching
 * modes = swapping context sets, so the hero never has to ask "am I in battle?".
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API ASGPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASGPlayerController();

	UFUNCTION(BlueprintCallable, Category = "Play Mode")
	void SetPlayMode(ESGPlayMode NewMode);

	/** The Tab menu (Skills / Inventory / Accessories / Settings). Opens only while exploring. */
	void ToggleHub();
	bool IsHubOpen() const { return bHubOpen; }

	UFUNCTION(BlueprintPure, Category = "Play Mode")
	ESGPlayMode GetPlayMode() const { return PlayMode; }

	/** Title screen (M8): shown at game start unless SGBattleSettings.bSkipTitleScreen. */
	void ShowTitleScreen();

	/** End screen (M8): shown after the final encounter is won. */
	void ShowEndScreen();

	/** A short notice at the top of the screen (pickups, story beats). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowToast(const FText& Message, float Seconds = 4.0f);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	// Battle menu input. Bound on the controller (not the hero) because menus belong to the player,
	// not to a body; they only fire while BattleContexts are active.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Battle")
	TObjectPtr<class UInputAction> ConfirmAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Battle")
	TObjectPtr<class UInputAction> CancelAction;

	// Axis2D: up/down moves through menus, left/right cycles targets.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Battle")
	TObjectPtr<class UInputAction> NavigateAction;

	// Reaction buttons during enemy attacks (M5). Data, not code, so a new reaction type (dodge) only
	// needs its input action added here.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Battle")
	TArray<FSGReactionInput> ReactionInputs;

	// Opens / closes the Tab menu (Tab / gamepad Start). Mapped in both the exploration and battle contexts
	// (the menu itself runs on the battle contexts). Soft so the default path works without a Blueprint edit.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TSoftObjectPtr<class UInputAction> MenuAction;

	// Contexts active while walking the dungeon (movement, camera, jump).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FSGInputContextEntry> ExplorationContexts;

	// Contexts active during battle (menu navigation, aim ring, parry). Empty until M2/M4/M5.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FSGInputContextEntry> BattleContexts;

private:
	void HandleConfirm();
	void HandleConfirmReleased();
	void HandleCancel();
	void HandleNavigate(const struct FInputActionValue& Value);
	void HandleReaction(FGameplayTag ReactionType);

	const TArray<FSGInputContextEntry>& ContextsFor(ESGPlayMode Mode) const;
	void AddContexts(const TArray<FSGInputContextEntry>& Contexts);
	void RemoveContexts(const TArray<FSGInputContextEntry>& Contexts);

	ESGPlayMode PlayMode = ESGPlayMode::Exploration;

	UPROPERTY(Transient) TObjectPtr<class USGToastWidget> Toast;

	// ---- Menu screens (M8) ----
	enum class EScreen : uint8 { None, Title, End };
	void OpenScreen(EScreen Which);
	void CloseScreen();
	void ConfirmScreen();
	UPROPERTY(Transient) TObjectPtr<class USGScreenWidget> Screen;
	EScreen ActiveScreen = EScreen::None;
	int32 ScreenIndex = 0;

	// ---- Debug input replay (SGBattleSettings.DebugInputScript) ----
	void StepDebugInput();
	TArray<FString> DebugInputSteps;
	FTimerHandle DebugInputTimer;

	// ---- Tab menu ----
	void CloseHub();
	UPROPERTY(Transient) TObjectPtr<class USGHubWidget> Hub;
	bool bHubOpen = false;
};
