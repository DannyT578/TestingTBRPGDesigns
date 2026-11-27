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

/**
 * Greybox battle UI: turn order (top), message line, hero HP/Spirit (bottom-left),
 * enemy list with the current target (right), and the action / game-over menu (bottom-centre).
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

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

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
};
