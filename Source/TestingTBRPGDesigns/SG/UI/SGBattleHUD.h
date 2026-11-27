#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SGBattleHUD.generated.h"

class UCanvasPanel;
class UProgressBar;
class UTextBlock;

/** One line of the action menu as the HUD shows it. */
USTRUCT(BlueprintType)
struct FSGMenuEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Battle HUD")
	FText Label;

	UPROPERTY(BlueprintReadOnly, Category = "Battle HUD")
	bool bEnabled = true;
};

/** Everything the HUD needs to draw the aim ring this frame (pushed by the battle flow, M4). */
USTRUCT(BlueprintType)
struct FSGAimRingView
{
	GENERATED_BODY()

	// False hides the ring (the grade pop-up may still fade out).
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") bool bVisible = false;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") float InnerRadius = 70.0f;
	// Outer ring radius / inner ring radius (1 = aligned).
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") float OuterScale = 3.0f;
	// +/- scale around 1 that counts as Perfect / Good (drawn as faint guide rings).
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") float PerfectBand = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") float GoodBand = 0.0f;
	// True while the button is held and the outer ring is closing.
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") bool bClosing = false;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") int32 Step = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") int32 NumSteps = 1;
	// A grade was just scored: pop up its label in its colour.
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") bool bNewGrade = false;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") FText GradeLabel;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Ring") FLinearColor GradeColor = FLinearColor::White;
};

/**
 * Greybox battle UI: turn order (top), message line, hero HP/Spirit (bottom-left),
 * enemy list with the current target (right), and the action / game-over menu (bottom-centre).
 * Drawn on top in NativePaint: a bobbing chevron over the targeted enemy, and the aim ring around it.
 *
 * Built in C++ (no WBP asset) so the battle works out of the box. It only DISPLAYS what the
 * battle flow pushes into it; all rules and input live in USGBattleSubsystem. A WBP_ subclass can
 * override BuildLayout... later, or the setters can be called from Blueprint for a styled version.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGBattleHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetTurnOrder(const FText& Text);

	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetMessage(const FText& Text);

	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetHeroStatus(const FText& Name, float Health, float MaxHealth, float Spirit, float MaxSpirit);

	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetEnemyList(const FText& Text);

	/** Shows a menu with a highlighted entry; an empty Entries array hides it. */
	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetMenu(const FText& Title, const TArray<FSGMenuEntry>& Entries, int32 SelectedIndex);

	/** The enemy the chevron hovers over and the ring surrounds. Null hides the marker. */
	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetTargetActor(AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetAimRing(const FSGAimRingView& View);

	/** Pops a label up over an actor's head (PARRY!, PERFECT DEFENSE!). Uses the same fading pop-up as aim grades. */
	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void ShowPopup(const FText& Label, const FLinearColor& Color, AActor* Over);

	/** Debug/tuning cue (M5): a pulsing marker over Defender while a reaction window is open. Null hides it. */
	UFUNCTION(BlueprintCallable, Category = "Battle HUD")
	void SetReactionCue(AActor* Defender);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// Height of the target chevron above the top of the enemy's capsule.
	UPROPERTY(EditDefaultsOnly, Category = "Battle HUD|Target", meta = (Units = "cm"))
	float MarkerHeightOffset = 45.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Battle HUD|Target")
	FLinearColor MarkerColor = FLinearColor(1.0f, 0.78f, 0.3f);

	UPROPERTY(EditDefaultsOnly, Category = "Battle HUD|Reaction")
	FLinearColor ReactionCueColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.95f);

	// How long a grade label stays up after it is scored.
	UPROPERTY(EditDefaultsOnly, Category = "Battle HUD|Aim Ring", meta = (ClampMin = "0.1", Units = "s"))
	float GradePopupSeconds = 0.9f;

private:
	void BuildLayout();
	UTextBlock* MakeText(int32 FontSize, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset);

	UPROPERTY() TObjectPtr<UCanvasPanel> Root;
	UPROPERTY() TObjectPtr<UTextBlock> TurnOrderText;
	UPROPERTY() TObjectPtr<UTextBlock> MessageText;
	UPROPERTY() TObjectPtr<UTextBlock> HeroText;
	UPROPERTY() TObjectPtr<UProgressBar> HeroHealthBar;
	UPROPERTY() TObjectPtr<UProgressBar> HeroSpiritBar;
	UPROPERTY() TObjectPtr<UTextBlock> EnemyText;
	UPROPERTY() TObjectPtr<UTextBlock> MenuText;

	void DrawCircle(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2D& Center,
		float Radius, const FLinearColor& Color, float Thickness) const;

	TWeakObjectPtr<AActor> TargetActor;
	FSGAimRingView AimView;

	// Recomputed every tick from the target's world position (the camera sways, so it moves).
	bool bTargetOnScreen = false;
	FVector2D MarkerPosition = FVector2D::ZeroVector; // above the head
	FVector2D RingPosition = FVector2D::ZeroVector;   // centre of the body
	float HudTime = 0.0f;

	// Reaction-window cue over the defender's head.
	TWeakObjectPtr<AActor> CueActor;
	bool bCueOnScreen = false;
	FVector2D CuePosition = FVector2D::ZeroVector;
	float CueAge = 0.0f;

	/** Screen point above an actor's head (capsule top + MarkerHeightOffset). */
	bool ProjectAboveHead(const AActor* Actor, FVector2D& OutPosition) const;

	// Grade pop-up, kept here so it can outlive the ring by GradePopupSeconds.
	FText PopupLabel;
	FLinearColor PopupColor = FLinearColor::White;
	FVector2D PopupPosition = FVector2D::ZeroVector; // where the label's rise starts
	float PopupAge = -1.0f; // < 0 = none
};
